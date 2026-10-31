/*
 * flip_cells_explore.c - R0546 Gate 3 part A (ADR-0084 D4.8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
 * A-Q6 b"; specs/flip_core.md 3.5 T-EXPLORE, T-SENSE, T-RANDOM): the STATEFUL interleaving explorer of the REAL header
 * src/hal/rpi4/smp_flip_cells.h. It is the Gate 1 prototype's p1_explore.c (docs/prototype/, whose header comment follows unchanged) with one
 * edit: it includes the real header, with FC_YIELD defined as the switch to the scheduler, where the prototype included its host copy
 * fc_cells.h through fc_cells_ctx.h. Nothing else changed, so the committed figures of docs/prototype/p1_matrix_summary.out are the
 * expected figures (run_flip_cells_tests.sh compares them). Built and run by run_flip_cells_tests.sh; aarch64 host only (ctxsw.h).
 *
* p1_explore.c - R0546 Gate 1 revision 2, PROTOTYPE P1 (non-normative).  A STATEFUL interleaving explorer of fc_cells.h (the SAME code the board
 * would run) between four fibers, with TIME in the model and the continuous invariants Gate 2 attempt 1 (C1) asked for.
 *   core 0  : per field: draw (twice, so the draw spans cut to cut), cut, publish.  Never waits.
 *   core 2  : per target k = 1..V (target tick k*Q): release every hold that is due (also between targets, at expiry), take the newest
 *             publication, post the offset, WAIT FOR THE REPLY (arbitrarily late), then hold (or release) the buffer that left the screen.
 *   time    : the display's clock: `now` ticks 1..TEND (Q ticks per display period); in the LATCHED model the display applies the pending
 *             offset at every tick with now % Q == LAM, atomically with the tick.
 *   fw      : the firmware: processes the posted request at an arbitrary instant between the post and the reply (the reply cannot precede it).
 * The scheduler is the only nondeterminism.  Invariants are checked after EVERY fiber step (not at one instant):
 *   M1 core 0's draw buffer is neither the displayed buffer nor the one about to be displayed;      (the tear)
 *   M2 core 0's draw buffer is not in core 2's busy set;                                             (ownership)
 *   M3 core 0's draw buffer is neither closing nor published-and-unconsumed;
 *   M4 the displayed buffer and the pending buffer are in core 2's busy set;                         (a release never frees a buffer the display shows)
 *   M5 the displayed (and the pending) buffer still holds what it was published with.               (a shown buffer is not overwritten)
 *   L  liveness: the run ends with core 2 done.
 * STATEFUL: at every decision with two or more options, the abstract state (the world, each fiber's registers and live stack bytes) is hashed;
 * a state already visited is not explored again.  The search is therefore EXHAUSTIVE over the reachable abstract states of the bound, and
 * the count printed is states, not schedules.  `reuse` counts visited states in which core 0 has re-drawn into a buffer that had been
 * published before (the property rev 1's bound lacked: Gate 2 C1); `cdrop` those in which a cut found no free buffer.
 * Compile-time: NBUF, HOLDP (0: released at the reply; 1: held one period after the reply; 2: two periods), LATCHED (0: applied at once, 1: latched), STAGES (1: the first latch after the processing switches the screen; 2: the SECOND, the pipeline of Gate 2 attempt 2 B2),
 * Q, LAM, FIELDS (F), TARGETS (V), mutants MUT_*.   Run: ./x [random_runs [seed]]   (no argument: exhaustive)
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ctxsw.h"
/* the explorer's glue: FC_YIELD becomes a switch to the scheduler, then the REAL header (was: #include "fc_cells_ctx.h") */
void fc_yield_hook(void);
#define FC_YIELD() fc_yield_hook()
#include "smp_flip_cells.h"

#ifndef NBUF
#define NBUF 4
#endif
#ifndef HOLDP
#define HOLDP 2      /* the hold, in display periods after the reply: 0 = released at the reply, 1 = one period, 2 = two periods (ADR-0084 rev 3 D4.5) */
#endif
#ifndef STAGES
#define STAGES 1     /* the latched model's pipeline: 1 = the offset is applied at the first latch after the processing, 2 = at the SECOND (Gate 2 attempt 2, B2) */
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
#define TEND (TARGETS * Q + Q)
#define STACK 4096

enum { IDLE = 0, POSTED = 1, PROCESSED = 2 };
typedef struct { co_t ctx; char stack[STACK] __attribute__((aligned(16))); int done; } fiber_t;
static fiber_t fib[4];
static co_t sched;
static int cur;

static struct {
    fc_pub_t P; fc_back_t B; fc0_t c0; fc2_t s2;
    int tok[FC_MAXBUF], pubtok[FC_MAXBUF], ever[FC_MAXBUF];
    int now, disp, pend, stg;
    int req_state, req_idx, S2, ti;
    int wait2, wait_reply;
    int reuse, cdrop_seen, core2_done;
} W;
static long violations; static const char *vmsg;
static void fail(const char *m) { if (!violations) vmsg = m; violations++; }

void fc_yield_hook(void) { co_switch(&fib[cur].ctx, &sched); }

static void core0(void)
{
    int n;
    for (n = 1; n <= FIELDS; n++) {
        FC_YIELD(); W.tok[W.c0.d] = n;                      /* the first rows of the field */
        FC_YIELD(); W.tok[W.c0.d] = n;                      /* ... the draw goes on until the next cut */
        FC_YIELD();
        {
            uint32_t old = W.c0.d;
            if (fc0_cut(&W.c0, &W.P, &W.B)) {
                W.pubtok[old] = W.tok[old];
                if (W.ever[W.c0.d]) { if (W.reuse < 2) W.reuse++; }
                W.ever[old] = 1;
            } else { if (W.cdrop_seen < 2) W.cdrop_seen++; }
        }
        fc0_publish(&W.c0, &W.P, 0);
    }
    fib[0].done = 1;
}

static void core2(void)
{
    int k;
    for (k = 1; k <= TARGETS; k++) {
        for (;;) {
            uint64_t thr = (uint64_t)k * Q, e = fc2_next_due(&W.s2);
            if (e < thr) thr = e;
            W.wait2 = (int)thr;                              /* blocked until the target or the earliest hold expiry */
            FC_YIELD();
            W.wait2 = 0;
            fc2_release_due(&W.s2, &W.B, (uint64_t)W.now);
            if (W.now >= k * Q) break;
        }
        {
#ifdef MUT_BUSY_LATE
            uint32_t idx = fc2_take_read(&W.s2, &W.P);            /* MUTANT: the request is posted BEFORE the reservation is stored (an equivalent mutant) */
            if (idx != FC_NONE) {
                FC_YIELD();
                W.ti = W.now; W.req_idx = (int)idx; W.req_state = POSTED;
                fc2_commit(&W.s2, &W.B);
            }
            if (idx != FC_NONE) {
                int tr, old;
                W.wait_reply = 1; FC_YIELD(); W.wait_reply = 0;
                tr = W.now; W.req_state = IDLE;
                old = W.S2; W.S2 = (int)idx;
#if HOLDP == 0
                fc2_release(&W.s2, &W.B, (uint32_t)old);
#else
                fc2_hold(&W.s2, (uint32_t)old, (uint64_t)(tr + HOLDP * Q));
#endif
            }
#else
            uint32_t idx = fc2_take(&W.s2, &W.P, &W.B);
            if (idx != FC_NONE) {
                int tr, old;
                FC_YIELD();
                W.ti = W.now; W.req_idx = (int)idx; W.req_state = POSTED;
                W.wait_reply = 1; FC_YIELD(); W.wait_reply = 0;       /* the reply: after the firmware processed the request */
                tr = W.now; W.req_state = IDLE;
                old = W.S2; W.S2 = (int)idx;
#if HOLDP == 0
                fc2_release(&W.s2, &W.B, (uint32_t)old);              /* released at the reply */
#else
#ifdef MUT_HOLD_ISSUE
                fc2_hold(&W.s2, (uint32_t)old, (uint64_t)(W.ti + HOLDP * Q)); /* MUTANT (rev 1's anchor): the hold runs from the ISSUE, not the reply */
#else
                fc2_hold(&W.s2, (uint32_t)old, (uint64_t)(tr + HOLDP * Q));   /* HOLDP display periods after the reply */
#endif
#endif
            }
#endif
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
            if (W.stg >= 0) { W.disp = W.stg; W.stg = -1; }      /* the staged request reaches the screen at this latch ... */
            if (W.pend >= 0) { W.stg = W.pend; W.pend = -1; }    /* ... and the processed one is staged: it needs one more latch */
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
        FC_YIELD();                                              /* blocked until a request is posted (or core 2 is done) */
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

static int in_busy(int b) { return (W.s2.busy >> b) & 1; }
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
}

static void reset(void)
{
    int i;
    memset(&W, 0, sizeof W);
    W.c0.nbuf = NBUF; W.s2.nbuf = NBUF; W.c0.d = 1; W.s2.busy = 1u;   /* buffer 0 is on the screen from boot */
    W.disp = 0; W.pend = -1; W.stg = -1; W.S2 = 0; W.ever[0] = 1;
#ifdef MUT_SPLIT_WORD
    atomic_store(&W.B.tail, 0); atomic_store(&W.B.busy, 1u);
#else
    atomic_store(&W.B.back, fc_pack(0, 1u));
#endif
    for (i = 0; i < 4; i++) {
        memset(&fib[i], 0, sizeof fib[i]);
        fib[i].ctx.sp = (uint64_t)(fib[i].stack + STACK - 64);
        fib[i].ctx.r[11] = (uint64_t)trampoline;
    }
}

static int runnable(int i)
{
    if (fib[i].done) return 0;
    if (i == 2) { if (W.wait_reply && W.req_state != PROCESSED) return 0; if (W.wait2 && W.now < W.wait2) return 0; return 1; }
    if (i == 3) return W.req_state == POSTED || W.core2_done;
    return 1;
}

/* ---- the state hash: the world, each fiber's saved registers and live stack bytes ---- */
static inline uint64_t mix(uint64_t h, uint64_t v) { h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); h *= 0xFF51AFD7ED558CCDull; h ^= h >> 32; return h; }
static uint64_t state_hash(void)
{
    uint64_t h = 0x1234567ull; uint32_t i; int j;
    h = mix(h, atomic_load(&W.P.head)); h = mix(h, W.c0.head); h = mix(h, W.c0.d); h = mix(h, W.c0.nclosing);
    for (i = 0; i < W.c0.nclosing; i++) h = mix(h, W.c0.closing[i]);
    for (i = 0; i < FC_Q; i++) h = mix(h, W.P.slot_idx[i]);
#ifdef MUT_SPLIT_WORD
    h = mix(h, atomic_load(&W.B.tail)); h = mix(h, atomic_load(&W.B.busy));
#else
    h = mix(h, atomic_load(&W.B.back));
#endif
    h = mix(h, W.s2.tail); h = mix(h, W.s2.busy); h = mix(h, W.s2.nheld);
    for (i = 0; i < W.s2.nheld; i++) { h = mix(h, W.s2.held_idx[i]); h = mix(h, W.s2.held_until[i]); }
    for (j = 0; j < (int)FC_MAXBUF; j++) { h = mix(h, (uint64_t)W.tok[j]); h = mix(h, (uint64_t)W.pubtok[j]); h = mix(h, (uint64_t)W.ever[j]); }
    h = mix(h, (uint64_t)W.now); h = mix(h, (uint64_t)W.disp); h = mix(h, (uint64_t)(W.pend + 1)); h = mix(h, (uint64_t)(W.stg + 1)); h = mix(h, (uint64_t)W.req_state);
    h = mix(h, (uint64_t)W.req_idx); h = mix(h, (uint64_t)W.S2); h = mix(h, (uint64_t)W.ti); h = mix(h, (uint64_t)W.wait2); h = mix(h, (uint64_t)W.wait_reply);
    h = mix(h, (uint64_t)W.reuse); h = mix(h, (uint64_t)W.cdrop_seen);
    for (j = 0; j < 4; j++) {
        h = mix(h, (uint64_t)fib[j].done);
        if (!fib[j].done) {
            const uint64_t *p = (const uint64_t *)&fib[j].ctx; int w;
            for (w = 0; w < 15; w++) h = mix(h, p[w]);                 /* x19-x30 (12 slots), the x30 slot, sp */
            {
                uintptr_t lo = (uintptr_t)fib[j].ctx.sp, hi = (uintptr_t)(fib[j].stack + STACK - 64);
                for (; lo < hi; lo += 8) h = mix(h, *(const uint64_t *)lo);
            }
        }
    }
    return h ? h : 1;
}

/* ---- the visited set (open addressing, 64-bit hashes) ---- */
static uint64_t *vis; static uint64_t vmask, vcount;
static int visit_new(uint64_t h)       /* 1 if h was not present (and is now), 0 if it was */
{
    uint64_t i = h & vmask;
    while (vis[i]) { if (vis[i] == h) return 0; i = (i + 1) & vmask; }
    vis[i] = h; vcount++;
    if (vcount * 10 > (vmask + 1) * 7) { fprintf(stderr, "visited set over 70%% full: raise VBITS\n"); exit(3); }
    return 1;
}

#define MAXDEPTH 4000
static int choice[MAXDEPTH], nopt[MAXDEPTH]; static int depth;
static unsigned long long runs, states, st_reuse, st_cdrop, maxd; static long vruns;
static const char *firstmsg;

/* one run: follow choice[0..depth-1], then extend with option 0, hashing each new decision. Returns the depth of the last recorded decision + 1
 * (negated when the run was cut short by a state already visited). */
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
                    if (!visit_new(h)) { nopt[d] = 0; choice[d] = 0; d++; return -d; }          /* pruned: a state already explored */
                    states++; if (W.reuse) st_reuse++; if (W.cdrop_seen) st_cdrop++;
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
    printf("# NBUF=%d HOLDP=%d LATCHED=%d STAGES=%d Q=%d LAM=%d FIELDS=%d TARGETS=%d TEND=%d %s\n", NBUF, HOLDP, LATCHED, STAGES, Q, LAM, FIELDS, TARGETS, TEND, maxruns ? "random" : "exhaustive (stateful)");
    if (maxruns) {
        unsigned long long r; long viol = 0;
        for (r = 0; r < maxruns; r++) { run_once(1, &seed, 0); runs++; if (violations) { viol++; if (!firstmsg) firstmsg = vmsg; } }
        printf("runs=%llu violating=%ld first=\"%s\"\n", runs, viol, firstmsg ? firstmsg : "-");
        return viol ? 1 : 0;
    } else {
        int d;
        vmask = (1ull << vbits) - 1; vis = calloc(vmask + 1, sizeof *vis);
        depth = 0;
        for (;;) {
            d = run_once(0, NULL, 1); runs++;
            if (violations) { vruns++; if (!firstmsg) firstmsg = vmsg; }
            if (d < 0) d = -d;
            if ((unsigned long long)d > maxd) maxd = (unsigned long long)d;
            for (d = d - 1; d >= 0; d--) { if (choice[d] + 1 < nopt[d]) { choice[d]++; depth = d + 1; break; } }
            if (d < 0) break;
        }
        printf("states=%llu runs=%llu violating_runs=%ld first=\"%s\" reuse_states=%llu cdrop_states=%llu max_depth=%llu\n", states, runs, vruns, firstmsg ? firstmsg : "-", st_reuse, st_cdrop, maxd);
        return vruns ? 1 : 0;
    }
}
