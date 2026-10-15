/* flip_cells_threads.c - R0546 Gate 3 part A (ADR-0084 D4.8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
 * A-Q6 b"; specs/flip_core.md 3.5 T-THREADS): the REAL header src/hal/rpi4/smp_flip_cells.h under three real threads. It is the Gate 1
 * prototype's p1_threads.c (docs/prototype/; its comment follows) with two edits: it includes the real header (was fc_cells.h), and core 0's
 * drop counter is c0.cdrop (the header's name; the printed key core0_drops is unchanged). Built and run by run_flip_cells_tests.sh.
 */
/* p1_threads.c - R0546 Gate 1 revision 3, PROTOTYPE P1c (non-normative): the SAME fc_cells.h under three real threads (core 0, core 2, the
 * display/firmware), acquire/release only, optionally under -fsanitize=thread.  The display applies a request at the next "vsync" (LATCHED; STAGES 2: at
 * the SECOND vsync after it) or at the post.  Revision 3 (Gate 2 attempt 2, N6): ONE hold definition with the header, the explorer and the worker - the
 * buffer that left the screen is held until REPLY + HOLDP periods + one margin tick (HOLDP 2: ADR-0084 rev 3 D4.5; 1: rev 2's; 0: released at the reply),
 * on a clock of TPP = 4 ticks per period (the display thread advances it every 25 us; the vsync is every 4th tick; the margin m is ONE tick), held and
 * released through the header's fc2_hold / fc2_release_due.  A slow reply (a sleep between the post and the reply) is part of the test. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdatomic.h>
#include "smp_flip_cells.h"
#ifndef NBUF
#define NBUF 5
#endif
#ifndef HOLDP
#define HOLDP 2
#endif
#ifndef STAGES
#define STAGES 1
#endif
#define TPP 4            /* ticks per display period */
#ifndef LATCHED
#define LATCHED 1
#endif
#define FIELDS 20000
static fc_pub_t P; static fc_back_t B; static fc0_t c0; static fc2_t s2;
static _Atomic int tok[FC_MAXBUF], pubtok[FC_MAXBUF], vs, tk, scr, req_pending, req_idx, stg_idx = -1, run = 1;
static _Atomic long viol, shown;
static unsigned rs(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }
static void apply(int idx) { if (atomic_load(&tok[idx]) != atomic_load(&pubtok[idx])) atomic_fetch_add(&viol, 1); atomic_store(&scr, idx); atomic_fetch_add(&shown, 1); }
static void *core0(void *a)
{
    unsigned s = 1; int n;
    (void)a;
    for (n = 1; n <= FIELDS; n++) {
        if ((int)c0.d == atomic_load(&scr)) atomic_fetch_add(&viol, 1);
        atomic_store(&tok[c0.d], n);
        if (rs(&s) % 3 == 0) usleep(rs(&s) % 40);
        { uint32_t old = c0.d; if (fc0_cut(&c0, &P, &B)) atomic_store(&pubtok[old], atomic_load(&tok[old])); }
        fc0_publish(&c0, &P, 0);
        usleep(30 + rs(&s) % 60);
    }
    atomic_store(&run, 0);
    return 0;
}
static void *core2(void *a)
{
    int k = 0, S = 0; unsigned s = 2; (void)a;
    while (atomic_load(&run)) {
        int v = atomic_load(&vs);
        fc2_release_due(&s2, &B, (uint64_t)atomic_load(&tk));            /* holds are released at expiry, whenever core 2 looks */
        if (v == k) { usleep(5); continue; }
        k = v;
        { uint32_t idx = fc2_take(&s2, &P, &B);
          if (idx != FC_NONE) {
              if (LATCHED) { atomic_store(&req_idx, (int)idx); atomic_store(&req_pending, 1); } else apply((int)idx);
              if (rs(&s) % 4 == 0) usleep(rs(&s) % 300);                  /* a slow reply (several vsyncs at 100 us per vsync) */
              {
                  uint64_t tr = (uint64_t)atomic_load(&tk);               /* the reply */
                  if (HOLDP == 0) fc2_release(&s2, &B, (uint32_t)S); else fc2_hold(&s2, (uint32_t)S, tr + (uint64_t)HOLDP * TPP + 1u);
              }
              S = (int)idx; } }
    }
    return 0;
}
static void *display(void *a)
{
    (void)a;
    while (atomic_load(&run)) {
        usleep(25);
        if ((atomic_fetch_add(&tk, 1) + 1) % TPP) continue;
        atomic_fetch_add(&vs, 1);
#if STAGES == 2
        if (stg_idx >= 0) { apply(stg_idx); stg_idx = -1; }               /* the staged request reaches the screen at this vsync ... */
        if (atomic_exchange(&req_pending, 0)) stg_idx = atomic_load(&req_idx);   /* ... and the processed one is staged */
#else
        if (atomic_exchange(&req_pending, 0)) apply(atomic_load(&req_idx));
#endif
    }
    return 0;
}
int main(void)
{
    pthread_t t0, t2, td;
    c0.nbuf = NBUF; s2.nbuf = NBUF; c0.d = 1; s2.busy = 1u;
#ifdef MUT_SPLIT_WORD
    atomic_store(&B.tail, 0); atomic_store(&B.busy, 1u);
#else
    atomic_store(&B.back, fc_pack(0, 1u));
#endif
    pthread_create(&t0, 0, core0, 0); pthread_create(&t2, 0, core2, 0); pthread_create(&td, 0, display, 0);
    pthread_join(t0, 0); pthread_join(t2, 0); pthread_join(td, 0);
    printf("NBUF=%d HOLDP=%d STAGES=%d LATCHED=%d fields=%d shown=%ld core0_drops=%llu core2_repeats=%llu core2_drops=%llu violations=%ld\n", NBUF, HOLDP, STAGES, LATCHED, FIELDS, (long)shown,
           (unsigned long long)c0.cdrop, (unsigned long long)s2.frep, (unsigned long long)s2.fdrop, (long)viol);
    return viol ? 1 : 0;
}
