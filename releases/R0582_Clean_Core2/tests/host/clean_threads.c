/* clean_threads.c - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md
 * revision 3, CC-15.6 T-THREADS [r2, N-5], CC-16 M-ACQ). Model in force: Opus 5.5.
 * THE REAL HEADER src/hal/rpi4/smp_flip_cells.h UNDER THREE REAL THREADS, WITH THE CLEAN. R0546's flip_cells_threads.c is a whole program with static
 * threads and cannot be reused by inclusion (CC-15.6); this file is a COPY OF ITS STRUCTURE (its display thread, its clock of TPP ticks a period, its
 * hold of reply + HOLDP periods + one tick, said so) with the clean added:
 *   core 0  writes the drawn buffer's PIXELS - a plain uint8_t array per buffer, PIXB bytes, every byte the field number - while it is D, then cuts
 *           and publishes (A-4.D1: no clean on core 0).
 *   core 2  between targets: the head check (fc2_clean_next: the acquire load of head, the newest slot's span) and, on a new head, THE CLEAN: a plain
 *           READ of every byte of that buffer (the clean's operand, after the acquire: core 0's last stores must be visible to it), recording what it
 *           saw (clean_tok), then the mark; at a target: fc2_take_read_l1, the take-time clean when fc2_needs_clean, fc2_commit, the post.
 *   check   at every post: the buffer's clean saw its PUBLISHED content (clean_tok == pubtok, and every byte equal) - the threads' form of M6; a
 *           mismatch is a violation.
 * Under -fsanitize=thread the plain pixel writes of core 0 and reads of core 2 are ordered ONLY by the protocol (head release/acquire one way, back
 * the other): 0 reports required. MUT_CLN_ACQ_RELAXED (the header's mutant: the spin's head load relaxed, M-ACQ) must be REPORTED (a data race on the
 * pixels). A real thread test cannot see cache ordering (stated: CC-15.6). Built and run by run_clean_threads.sh. */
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
#ifndef LATCHED
#define LATCHED 1
#endif
#ifndef FIELDS
#define FIELDS 20000
#endif
#define TPP 4
#define PIXB 256u                 /* bytes a buffer: four "lines" of 64 */
static fc_pub_t P; static fc_back_t B; static fc0_t c0; static fc2_t s2; static fc2k_t K; static fc_ctl_t C;
static uint8_t pix[FC_MAXBUF][PIXB] __attribute__((aligned(64)));
static int clean_tok[FC_MAXBUF];  /* core 2's private record of what its last clean of each buffer read */
static _Atomic int tok[FC_MAXBUF], pubtok[FC_MAXBUF], vs, tk, scr, req_pending, req_idx, stg_idx = -1, run = 1;
static _Atomic long viol, shown, cleans, late_takes;
static volatile unsigned sink;
static unsigned rs(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }
static void apply(int idx) { if (atomic_load(&tok[idx]) != atomic_load(&pubtok[idx])) atomic_fetch_add(&viol, 1); atomic_store(&scr, idx); atomic_fetch_add(&shown, 1); }
static void clean(uint64_t addr, uint64_t len)
{
    uint32_t b = (uint32_t)(addr / PIXB), i, sum = 0u, first = pix[b][0], same = 1u;
    for (i = 0u; i < len; i++) { sum += pix[b][i]; if (pix[b][i] != first) same = 0u; }
    sink = sum;
    clean_tok[b] = same ? (int)first : -1;
    atomic_fetch_add(&cleans, 1);
}
static void *core0(void *a)
{
    unsigned s = 1; int n; uint32_t i;
    (void)a;
    for (n = 1; n <= FIELDS; n++) {
        if ((int)c0.d == atomic_load(&scr)) atomic_fetch_add(&viol, 1);
        atomic_store(&tok[c0.d], n);
        for (i = 0u; i < PIXB; i++) pix[c0.d][i] = (uint8_t)n;           /* the draw: plain stores into the D buffer */
        if (rs(&s) % 3 == 0) usleep(rs(&s) % 40);
        { uint32_t old = c0.d; if (fc0_cut(&c0, &P, &B)) atomic_store(&pubtok[old], atomic_load(&tok[old])); }
        fc0_publish(&c0, &P, 0);
        usleep(30 + rs(&s) % 60);
    }
    atomic_store(&run, 0);
    return 0;
}
static void post_check(uint32_t idx)
{
    if (clean_tok[idx] != (int)(uint8_t)atomic_load(&pubtok[idx])) atomic_fetch_add(&viol, 1);   /* M6: the clean read the published content */
}
static void *core2(void *a)
{
    int k = 0, S = 0; unsigned s = 2; (void)a;
    while (atomic_load(&run)) {
        int v = atomic_load(&vs);
        fc2_release_due(&s2, &B, (uint64_t)atomic_load(&tk));
        if (v == k) {                                                     /* the spin: the head check and the clean */
            uint64_t h, ad, ln;
            if (fc2_clean_next(&K, &P, &C, &h, &ad, &ln)) { clean(ad, ln); fc2_clean_mark(&K, h); }
            else usleep(5);
            continue;
        }
        k = v;
        { uint64_t h, ad, ln; uint32_t idx = fc2_take_read_l1(&s2, &K, &P, &C, &h);
          if (idx == FC_REFUSED) { fc2_commit(&s2, &B); continue; }
          if (idx != FC_NONE) {
              if (fc2_needs_clean(&K, h)) { atomic_fetch_add(&late_takes, 1); if (fc2_clean_span(&C, idx, &ad, &ln)) { clean(ad, ln); fc2_clean_mark(&K, h); } }
              fc2_commit(&s2, &B);
              post_check(idx);
              if (LATCHED) { atomic_store(&req_idx, (int)idx); atomic_store(&req_pending, 1); } else apply((int)idx);
              if (rs(&s) % 4 == 0) usleep(rs(&s) % 300);
              {
                  uint64_t tr = (uint64_t)atomic_load(&tk);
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
        if (stg_idx >= 0) { apply(stg_idx); stg_idx = -1; }
        if (atomic_exchange(&req_pending, 0)) stg_idx = atomic_load(&req_idx);
#else
        if (atomic_exchange(&req_pending, 0)) apply(atomic_load(&req_idx));
#endif
    }
    return 0;
}
int main(void)
{
    pthread_t t0, t2, td; uint32_t b, i;
    c0.nbuf = NBUF; s2.nbuf = NBUF; c0.d = 1; s2.busy = 1u;
    for (b = 0u; b < FC_MAXBUF; b++) for (i = 0u; i < PIXB; i++) pix[b][i] = 0u;
    clean_tok[0] = 0;
    atomic_store(&B.back, fc_pack(0, 1u));
    fc2k_init(&K);
    C.nbuf = NBUF; C.height = 1u; C.pitch_bytes = PIXB;
    if (!fc_ctl_fill_clean(&C, 0u, PIXB, 64u, 1u, PIXB, NBUF)) { printf("fc_ctl_fill_clean refused the test's ctl\n"); return 2; }
    pthread_create(&t0, 0, core0, 0); pthread_create(&t2, 0, core2, 0); pthread_create(&td, 0, display, 0);
    pthread_join(t0, 0); pthread_join(t2, 0); pthread_join(td, 0);
    printf("NBUF=%d HOLDP=%d STAGES=%d LATCHED=%d fields=%d shown=%ld cleans=%ld late_takes=%ld core0_drops=%llu core2_repeats=%llu core2_drops=%llu violations=%ld\n",
           NBUF, HOLDP, STAGES, LATCHED, FIELDS, (long)shown, (long)cleans, (long)late_takes, (unsigned long long)c0.cdrop, (unsigned long long)s2.frep,
           (unsigned long long)s2.fdrop, (long)viol);
    return viol ? 1 : 0;
}
