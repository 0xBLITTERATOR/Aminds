/* p1_threads.c - R0546 Gate 1 PROTOTYPE P1c (non-normative): the SAME fc_cells.h under three real threads (core 0, core 2, the display/firmware),
 * acquire/release only, optionally under -fsanitize=thread. The display applies a request at the next "vsync" (latched) or at the post. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdatomic.h>
#include "fc_cells.h"
#ifndef NBUF
#define NBUF 4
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
static _Atomic long viol, shown, dropped_total;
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
        if (fc0_cut(&c0, &P, &B)) atomic_store(&pubtok[c0.closing[0]], n);
        fc0_publish(&c0, &P, 0);
        usleep(30 + rs(&s) % 60);
    }
    atomic_store(&run, 0);
    return 0;
}
static void *core2(void *a)
{
    int k = 0, S = 0, nh = 0, held[4], until[4], i; unsigned s = 2; (void)a;
    while (atomic_load(&run)) {
        int v = atomic_load(&vs);
        if (v == k) { usleep(5); continue; }
        k = v;
        for (i = 0; i < nh; ) { if (v >= until[i]) { fc2_release(&s2, &B, held[i]); held[i] = held[nh-1]; until[i] = until[nh-1]; nh--; } else i++; }
        { uint32_t idx = fc2_take(&s2, &P, &B);
          if (idx != FC_NONE) {
              int vp = atomic_load(&vs);
              if (LATCHED) { atomic_store(&req_idx, (int)idx); atomic_store(&req_pending, 1); } else apply((int)idx);
              if (rs(&s) % 4 == 0) usleep(rs(&s) % 30);                      /* a slow reply */
              if (HOLD_VS == 0) fc2_release(&s2, &B, S); else { held[nh] = S; until[nh] = vp + HOLD_VS; nh++; }
              S = (int)idx; } }
    }
    dropped_total = (long)s2.fdrop;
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
