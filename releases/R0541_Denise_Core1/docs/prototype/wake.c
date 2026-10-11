/* R0541 Gate 1 prototype P-WAKE (non-normative): the worker's monitor wait (ldaxr + wfe on the published word, woken by the
 * publisher's stlr) runs on this host's aarch64 cores, with a message-passing check and the mutant "monitored word != stored word". */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
typedef struct { _Alignas(128) _Atomic uint64_t w; } pub_t;
typedef struct { _Alignas(128) _Atomic uint64_t w; } alt_t;
static pub_t PUB; static alt_t ALT; static _Atomic uint64_t DONE; static uint64_t PAYLOAD[64];
static int MUT, N = 200000;
static uint64_t ldaxr64(const _Atomic uint64_t *p) { uint64_t v; __asm__ volatile("ldaxr %0, [%1]" : "=r"(v) : "r"(p) : "memory"); return v; }
static void *worker(void *arg)
{
    uint64_t consumed = 0, bad = 0; (void)arg;
    while (consumed < (uint64_t)N) {
        /* the R0536 shape: arm the monitor with ldaxr on the monitored word, compare, wfe */
        const _Atomic uint64_t *mon = MUT ? &ALT.w : &PUB.w;
        (void)ldaxr64(mon);                                                /* arm: the real one marks PUB; the mutant marks ALT */
        uint64_t p = atomic_load_explicit(&PUB.w, memory_order_acquire);
        if (p == consumed) { __asm__ volatile("wfe" ::: "memory"); continue; }
        while (consumed < p) { consumed++; if (PAYLOAD[consumed & 63] != consumed) bad++; }
        atomic_store_explicit(&DONE, consumed, memory_order_release);
    }
    return (void *)(uintptr_t)bad;
}
int main(int argc, char **argv)
{
    pthread_t t; void *bad; struct timespec t0, t1; uint64_t i;
    MUT = argc > 1 && argv[1][0] == 'm'; if (argc > 2) N = atoi(argv[2]);
    pthread_create(&t, NULL, worker, NULL);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (i = 1; i <= (uint64_t)N; i++) {
        PAYLOAD[i & 63] = i;
        atomic_store_explicit(&PUB.w, i, memory_order_release);   /* stlr: clears the monitor's mark: the wake event */
        /* the producer waits for the consumer 1 in 16 rounds (a bounded queue: depth 1 .. 16) */
        if ((i & 15u) == 0) { uint64_t spin = 0; while (atomic_load_explicit(&DONE, memory_order_acquire) < i) { if (++spin > 400000000ull) { printf("HANG (%s) at round %llu: consumer never woke\n", MUT ? "mutant" : "real", (unsigned long long)i); _Exit(MUT ? 0 : 1); } } }
    }
    pthread_join(t, &bad);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    printf("%s: %d rounds, payload mismatches %llu, %.2f s\n", MUT ? "mutant" : "real", N, (unsigned long long)(uintptr_t)bad, (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
    return (uintptr_t)bad != 0;
}
