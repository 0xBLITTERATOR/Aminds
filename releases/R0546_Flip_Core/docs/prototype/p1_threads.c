/* p1_threads.c - R0546 Gate 1 revision 2, PROTOTYPE P1c (non-normative): the SAME fc_cells.h under three real threads (core 0, core 2, the
 * display/firmware), acquire/release only, optionally under -fsanitize=thread.  The display applies a request at the next "vsync" (LATCHED)
 * or at the post.  Revision 2: the hold is the ADR-0084 D4.5 hold, anchored on the REPLY (HOLD_VS 0: released at the reply; 1: until the
 * second vsync after the reply, i.e. one period plus the margin of one vsync), held and released through the header's fc2_hold /
 * fc2_release_due.  A slow reply (a sleep between the post and the reply) is part of the test. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdatomic.h>
#include "fc_cells.h"
#ifndef NBUF
#define NBUF 5
#endif
#ifndef HOLD_VS
#define HOLD_VS 1
#endif
#ifndef LATCHED
#define LATCHED 1
#endif
#define FIELDS 20000
static fc_pub_t P; static fc_back_t B; static fc0_t c0; static fc2_t s2;
static _Atomic int tok[FC_MAXBUF], pubtok[FC_MAXBUF], vs, scr, req_pending, req_idx, run = 1;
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
        fc2_release_due(&s2, &B, (uint64_t)v);                          /* holds are released at expiry, whenever core 2 looks */
        if (v == k) { usleep(5); continue; }
        k = v;
        { uint32_t idx = fc2_take(&s2, &P, &B);
          if (idx != FC_NONE) {
              if (LATCHED) { atomic_store(&req_idx, (int)idx); atomic_store(&req_pending, 1); } else apply((int)idx);
              if (rs(&s) % 4 == 0) usleep(rs(&s) % 300);                  /* a slow reply (several vsyncs at 100 us per vsync) */
              {
                  int vr = atomic_load(&vs);                              /* the reply */
                  if (HOLD_VS == 0) fc2_release(&s2, &B, (uint32_t)S); else fc2_hold(&s2, (uint32_t)S, (uint64_t)vr + 2u);
              }
              S = (int)idx; } }
    }
    return 0;
}
static void *display(void *a)
{
    (void)a;
    while (atomic_load(&run)) {
        usleep(100);
        atomic_fetch_add(&vs, 1);
        if (atomic_exchange(&req_pending, 0)) apply(atomic_load(&req_idx));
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
    printf("NBUF=%d HOLD_VS=%d LATCHED=%d fields=%d shown=%ld core0_drops=%llu core2_repeats=%llu core2_drops=%llu violations=%ld\n", NBUF, HOLD_VS, LATCHED, FIELDS, (long)shown,
           (unsigned long long)c0.fdrop, (unsigned long long)s2.frep, (unsigned long long)s2.fdrop, (long)viol);
    return viol ? 1 : 0;
}
