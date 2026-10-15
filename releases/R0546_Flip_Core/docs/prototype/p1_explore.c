/*
 * p1_explore.c - R0546 Gate 1 PROTOTYPE P1 (non-normative). Stateless exhaustive interleaving of fc_cells.h (the SAME code the board would run)
 * between three fibers: core 0 (draw / cut / publish), core 2 (take / post / release) and the display (vsync events, the firmware's offset
 * application, scan-out checks). A switch point (FC_YIELD) sits between every two shared-memory accesses. The schedule is a vector of choices;
 * the explorer re-runs the program from scratch for each vector (DFS) or samples random vectors.
 * Parameters (compile-time): NBUF, HOLD_VS (0: release the old buffer at the reply; 1: one vsync after the issue), LATCHED (0: the firmware
 * applies the offset at the post; 1: at the next vsync event), FIELDS, VSYNCS.
 * Invariants checked at every core-0 draw and every apply:
 *   I1 core 0 never draws into the buffer being scanned out;                        (the tear)
 *   I2 core 0 never draws into a buffer core 2 holds (S, I or held);                (ownership)
 *   I3 the buffer the firmware switches to still holds the token it was published with (a published buffer is not overwritten before it is shown).
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ctxsw.h"
#include "fc_cells_ctx.h"

#ifndef NBUF
#define NBUF 4
#endif
#ifndef HOLD_VS
#define HOLD_VS 1
#endif
#ifndef LATCHED
#define LATCHED 1
#endif
#ifndef FIELDS
#define FIELDS 2
#endif
#ifndef VSYNCS
#define VSYNCS 2
#endif

typedef struct { co_t ctx; char stack[65536] __attribute__((aligned(16))); int done; int blocked_on_vs; } fiber_t;
static fiber_t fib[3];
static co_t sched;
static int cur;

/* the shared world */
static fc_pub_t P; static fc_back_t B;
static fc0_t c0; static fc2_t s2;
static int tok[FC_MAXBUF];          /* content token of each buffer (0 = blank) */
static int pubtok[FC_MAXBUF];       /* the token a buffer carried when published */
static int vs;                      /* vsync counter (the display fiber advances it) */
static int scr;                     /* the buffer the display is scanning */
static int req_pending, req_idx;    /* latched request */
static long violations; static const char *vmsg;

static char dbg[200]; static void fail(const char *m) { if (!violations) { vmsg = m; snprintf(dbg,sizeof dbg,"d=%u scr=%d busy=%x head=%llu tail=%llu vs=%d", c0.d, scr, s2.busy, (unsigned long long)c0.head, (unsigned long long)s2.tail, vs); } violations++; }

void fc_yield_hook(void) { co_switch(&fib[cur].ctx, &sched); }

static void apply_offset(int idx)
{
    if (tok[idx] != pubtok[idx]) fail("I3: shown buffer was overwritten after publication");
    scr = idx;
}

static void core0(void)
{
    int n;
    for (n = 1; n <= FIELDS; n++) {
        FC_YIELD();
        if ((int)c0.d == scr) fail("I1: core 0 draws into the buffer being scanned out");
        if ((s2.busy >> c0.d) & 1u) fail("I2: core 0 draws into a buffer core 2 holds");
        tok[c0.d] = n;
        if (fc0_cut(&c0, &P, &B)) { pubtok[c0.closing[0]] = n; }
        fc0_publish(&c0, &P, 0);
    }
    fib[0].done = 1;
}

static void core2(void)
{
    int k, i, S = 0, nh = 0, held[4], until[4];
    for (k = 1; k <= VSYNCS; k++) {
        fib[2].blocked_on_vs = k;               /* wait for vsync k */
        FC_YIELD();
        for (i = 0; i < nh; ) {                  /* release every EXPIRED hold, and only those */
#ifdef MUT_REL_ALL
            if (1) {                                 /* MUTANT: every hold released at the next take, expired or not */
#else
            if (vs >= until[i]) {
#endif
                fc2_release(&s2, &B, held[i]); held[i] = held[nh - 1]; until[i] = until[nh - 1]; nh--; }
            else i++;
        }
        {
            int vs_post;
#ifdef MUT_BUSY_LATE
            uint32_t idx = fc2_take_read(&s2, &P);            /* MUTANT: the request is posted BEFORE the reservation is stored */
            if (idx != FC_NONE) {
                FC_YIELD();
                vs_post = vs;
                if (LATCHED) { req_pending = 1; req_idx = idx; } else { apply_offset(idx); }
                fc2_commit(&s2, &B);
#else
            uint32_t idx = fc2_take(&s2, &P, &B);
            if (idx != FC_NONE) {
                FC_YIELD();
                vs_post = vs;
                if (LATCHED) { req_pending = 1; req_idx = idx; } else { apply_offset(idx); }
#endif
                FC_YIELD();                      /* the reply */
                if (HOLD_VS == 0) { fc2_release(&s2, &B, S); }
                else { held[nh] = S; until[nh] = vs_post + HOLD_VS; nh++; }
                S = idx;
            }
        }
    }
    fib[2].blocked_on_vs = 0;
    fib[2].done = 1;
}

static void display(void)
{
    int k;
    for (k = 1; k <= VSYNCS; k++) {
        FC_YIELD();
        vs++;
        if (req_pending) { apply_offset(req_idx); req_pending = 0; }
        FC_YIELD();                              /* a scan-out step: the buffer on the screen is read */
    }
    fib[1].done = 1;
}

static void trampoline(void) { int i = cur; if (i == 0) core0(); else if (i == 1) display(); else core2(); co_switch(&fib[i].ctx, &sched); }

static void reset(void)
{
    memset(&P, 0, sizeof P); memset(&B, 0, sizeof B); memset(&c0, 0, sizeof c0); memset(&s2, 0, sizeof s2);
    memset(tok, 0, sizeof tok); memset(pubtok, 0, sizeof pubtok);
    vs = 0; scr = 0; req_pending = 0; req_idx = 0;
    c0.nbuf = NBUF; s2.nbuf = NBUF; c0.d = 1; s2.busy = 1u;   /* buffer 0 is on the screen from boot: the cell says so before either core runs */
#ifdef MUT_SPLIT_WORD
    atomic_store(&B.tail, 0); atomic_store(&B.busy, 1u);
#else
    atomic_store(&B.back, fc_pack(0, 1u));
#endif
    for (int i = 0; i < 3; i++) {
        fib[i].done = 0; fib[i].blocked_on_vs = 0;
        memset(&fib[i].ctx, 0, sizeof fib[i].ctx);
        fib[i].ctx.sp = (uint64_t)(fib[i].stack + sizeof fib[i].stack - 64);
        fib[i].ctx.r[11] = (uint64_t)trampoline;          /* x30: the first switch 'returns' into trampoline */
    }
}

#define MAXDEPTH 400
static int choice[MAXDEPTH], nopt[MAXDEPTH]; static int depth;
static unsigned long long runs;

/* one run following 'choice' as far as it goes (the rest: first runnable). Returns the depth reached. */
static int run_once(int randomize, unsigned *seed)
{
    int d = 0;
    reset(); violations = 0; vmsg = NULL;
    for (;;) {
        int opts[3], n = 0, i;
        for (i = 0; i < 3; i++) {
            if (fib[i].done) continue;
            if (i == 2 && fib[2].blocked_on_vs && vs < fib[2].blocked_on_vs) continue;     /* core 2 waits for its vsync */
            opts[n++] = i;
        }
        if (n == 0) break;
        {
            int pick;
            if (randomize) pick = rand_r(seed) % n;
            else if (d < depth) pick = choice[d] < n ? choice[d] : 0;
            else pick = 0;
            if (!randomize) { choice[d] = pick; nopt[d] = n; }
            cur = opts[pick];
        }
        co_switch(&sched, &fib[cur].ctx);
        d++;
        if (d >= MAXDEPTH) { fprintf(stderr, "depth exceeded\n"); exit(2); }
    }
    return d;
}

int main(int argc, char **argv)
{
    long total_viol = 0; unsigned long long maxruns = argc > 1 ? strtoull(argv[1], 0, 10) : 0; /* 0 = exhaustive */
    unsigned seed = argc > 2 ? (unsigned)atoi(argv[2]) : 1;
    const char *first = NULL; long fdrops = 0, reps = 0, fl = 0;
    printf("# NBUF=%d HOLD_VS=%d LATCHED=%d FIELDS=%d VSYNCS=%d %s\n", NBUF, HOLD_VS, LATCHED, FIELDS, VSYNCS, maxruns ? "random" : "exhaustive");
    if (maxruns) {
        unsigned long long r;
        for (r = 0; r < maxruns; r++) {
            run_once(1, &seed); runs++;
            if (violations) { total_viol++; if (!first) first = vmsg; }
            fdrops += (long)c0.fdrop; reps += (long)s2.frep;
        }
    } else {
        int d;
        depth = 0;
        for (;;) {
            d = run_once(0, NULL); runs++;
            if (violations) { total_viol++; if (!first) first = vmsg; }
            fdrops += (long)c0.fdrop; reps += (long)s2.frep; (void)fl;
            /* backtrack: advance the deepest choice that has another option */
            for (d = d - 1; d >= 0; d--) { if (choice[d] + 1 < nopt[d]) { choice[d]++; depth = d + 1; break; } }
            if (d < 0) break;
        }
    }
    printf("[%s] schedules=%llu violating=%ld first=\"%s\" (sum core0 drops=%ld, core2 repeats=%ld over all schedules)\n", dbg, runs, total_viol, first ? first : "-", fdrops, reps);
    return total_viol ? 1 : 0;
}
