/*
 * test_cores_wake_lat.c - R0541 T-WAKE-LAT, the wake protocol's latency (specs/denise_core1_host.md 3.12; ADR-0080 D12.1, D12.4 (N1, N-4),
 * RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutant 7's ordering variants). No machine: a `pub` word alone
 * in its 128 bytes, a worker thread that waits on it with the R0536 protocol in inline assembly (the form of tools/refexport/rx_cores.c's
 * rx_wait_pub: ldaxr arms the monitor and loads, the loaded value is compared, wfe), and a producer that stores `pub` (stlr) once per
 * millisecond for 2,000 rounds; the latency from the store to the worker's start of a "replay" is recorded.
 *   real                  the protocol: the 90th percentile of the latency is below the threshold (PASS);
 *   ldar-arms-nothing     the load is an ldar: nothing is monitored, a store does not wake the wfe, the worker waits until its wfe
 *                         returns without one (the event stream, or the virtual CPU): its MEDIAN is above the threshold - the test FAILS on it, as required;
 *   other-word            the monitor armed on another word (mutant 7's address variant, also killed structurally by rx_cores' assertion):
 *                         likewise;
 *   armed-after-compare   ldar, compare, then ldaxr (arm) and wfe: a store between the compare and the arm is lost. Under a paced producer
 *                         that window is rarely hit, so its latency is not separated - recorded, and left to the structural check of R0542's
 *                         assembly (D12.4: the compared register is the one ldaxr loaded).
 * THRESHOLD: measured, 550 ns (N-4; see THRESH_NS), so that the real protocol's p90 and the arm-nothing variant's p50 lie on opposite
 * sides - the spec's inferred 20 us does not hold on this host, whose wfe returns in under a microsecond without a wake event. A host without evtstrm (the event stream is what bounds a lost wake) is INVALID, never a pass; so is a host with
 * fewer than two CPUs. Usage: test_cores_wake_lat [real|ldar|other|after] (no argument: all four, exit 0 iff the real one passes and
 * the ldar and other-word ones fail).
 */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ROUNDS 2000
/* MEASURED at Gate 3 (N-4: the spec's 20 us was inferred from a 10 kHz event stream, a lost wake costing up to 100 us). On this host a
 * wfe without a wake event returns in under a microsecond (the virtual CPU's wfe; five runs: the real protocol's p90 292-375 ns, the
 * arm-nothing and other-word variants' p50 791-833 ns, docs/gate3/t_wake_lat.out), so the threshold sits between the two: 550 ns. */
#define THRESH_NS 550u
typedef struct { _Alignas(128) _Atomic uint64_t w; uint8_t pad[120]; } cell_t;
static cell_t PUB, OTHER;
static _Atomic uint64_t T_STORE[ROUNDS + 1];
static uint64_t LAT[ROUNDS + 1];
static int VARIANT;   /* 0 real, 1 ldar, 2 other, 3 after */
static _Atomic int STOP;

static uint64_t now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; }
static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); (void)pthread_setaffinity_np(pthread_self(), sizeof s, &s); }

#if defined(__aarch64__)
static void wait_pub(uint64_t seen)
{
    uint64_t v;
    switch (VARIANT) {
    case 0: __asm__ volatile("ldaxr %0, [%1]" : "=r"(v) : "r"(&PUB.w) : "memory"); if (v == seen) __asm__ volatile("wfe" ::: "memory"); break;
    case 1: __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(&PUB.w) : "memory"); if (v == seen) __asm__ volatile("wfe" ::: "memory"); break;
    case 2: { uint64_t x; __asm__ volatile("ldaxr %0, [%1]" : "=r"(x) : "r"(&OTHER.w) : "memory"); (void)x;
              __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(&PUB.w) : "memory"); if (v == seen) __asm__ volatile("wfe" ::: "memory"); break; }
    default: { uint64_t x; __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(&PUB.w) : "memory");
               if (v == seen) { __asm__ volatile("ldaxr %0, [%1]" : "=r"(x) : "r"(&PUB.w) : "memory"); (void)x; __asm__ volatile("wfe" ::: "memory"); } break; }
    }
}
#endif
static int g_wcpu;
static void *worker(void *arg)
{
    uint64_t seen = 0;
    (void)arg;
    pin(g_wcpu);
    while (seen < ROUNDS && !atomic_load(&STOP)) {
        uint64_t p = atomic_load_explicit(&PUB.w, memory_order_acquire);
        if (p == seen) {
#if defined(__aarch64__)
            wait_pub(seen);
#endif
            continue;
        }
        while (seen < p) { seen++; LAT[seen] = now_ns() - atomic_load(&T_STORE[seen]); }   /* the start of the replay of `seen` */
    }
    return NULL;
}
static int cmpu(const void *a, const void *b) { uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; return x < y ? -1 : x > y; }
static void run_variant(int v, uint64_t *p50, uint64_t *p90)
{
    pthread_t t; int i; static uint64_t s[ROUNDS];
    VARIANT = v; atomic_store(&PUB.w, 0); atomic_store(&STOP, 0);
    pthread_create(&t, NULL, worker, NULL);
    { struct timespec ts = { 0, 20000000 }; nanosleep(&ts, NULL); }
    for (i = 1; i <= ROUNDS; i++) {
        struct timespec ts = { 0, 1000000 };
        nanosleep(&ts, NULL);
        atomic_store(&T_STORE[i], now_ns());
        atomic_store_explicit(&PUB.w, (uint64_t)i, memory_order_release);   /* stlr: clears the worker's monitor - the wake */
    }
    { uint64_t d = now_ns() + 2000000000ull; while (now_ns() < d) { struct timespec ts = { 0, 1000000 }; nanosleep(&ts, NULL); if (atomic_load(&PUB.w) == ROUNDS && LAT[ROUNDS]) break; } }
    atomic_store(&STOP, 1);
#if defined(__aarch64__)
    __asm__ volatile("sev" ::: "memory");
#endif
    pthread_join(t, NULL);
    for (i = 0; i < ROUNDS; i++) s[i] = LAT[i + 1];
    qsort(s, ROUNDS, sizeof s[0], cmpu);
    *p50 = s[ROUNDS / 2]; *p90 = s[(ROUNDS * 9) / 10];
}

int main(int argc, char **argv)
{
    static const char *names[4] = { "real", "ldar-arms-nothing", "other-word", "armed-after-compare" };
    uint64_t p50[4] = { 0 }, p90[4] = { 0 };
    int only = -1, v, ncpu = 0, i, c0 = -1, c1 = -1, evt = 0, fails = 0;
    cpu_set_t s; FILE *f; char line[4096];
    if (argc > 1) { for (v = 0; v < 4; v++) if (!strncmp(argv[1], names[v], strlen(argv[1]))) only = v; }
    printf("=== R0541 T-WAKE-LAT: the wake protocol's latency (2,000 rounds, one store a millisecond; threshold %u ns, N-4) ===\n", THRESH_NS);
#if !defined(__aarch64__)
    puts("INVALID: not an aarch64 host (the protocol is ldaxr/wfe)"); return 2;
#endif
    f = fopen("/proc/cpuinfo", "r");
    if (f) { while (fgets(line, sizeof line, f)) if (strstr(line, "evtstrm")) evt = 1; fclose(f); }
    if (!evt) { puts("INVALID: the host has no evtstrm (the event stream that bounds a lost wake): the measurement means nothing here"); return 2; }
    CPU_ZERO(&s); (void)sched_getaffinity(0, sizeof s, &s);
    for (i = 0; i < CPU_SETSIZE; i++) if (CPU_ISSET(i, &s)) { if (c0 < 0) c0 = i; else if (c1 < 0) c1 = i; ncpu++; }
    if (ncpu < 2) { puts("INVALID: fewer than two CPUs"); return 2; }
    pin(c0); g_wcpu = c1;
    printf("  host: evtstrm present; producer cpu %d, worker cpu %d\n", c0, c1);
    for (v = 0; v < 4; v++) {
        if (only >= 0 && v != only) continue;
        run_variant(v, &p50[v], &p90[v]);
        printf("  %-20s p50 %7llu ns  p90 %7llu ns\n", names[v], (unsigned long long)p50[v], (unsigned long long)p90[v]);
    }
    if (only >= 0) {
        int pass = p90[only] < THRESH_NS;
        printf("  [%s] %s: p90 %llu ns %s the threshold\n", pass ? "PASS" : "FAIL", names[only], (unsigned long long)p90[only], pass ? "below" : "not below");
        return pass ? 0 : 1;
    }
    if (p90[0] < THRESH_NS) printf("  [PASS] real: p90 %llu ns below %u ns\n", (unsigned long long)p90[0], THRESH_NS); else { printf("  [FAIL] real: p90 %llu ns\n", (unsigned long long)p90[0]); fails++; }
    if (p50[1] > THRESH_NS) printf("  [PASS] ldar-arms-nothing FAILS the test: its p50 %llu ns is above the threshold (the real p90 and its p50 on opposite sides)\n", (unsigned long long)p50[1]);
    else { printf("  [FAIL] ldar-arms-nothing is not separated (p50 %llu ns)\n", (unsigned long long)p50[1]); fails++; }
    if (p50[2] > THRESH_NS) printf("  [PASS] other-word FAILS the test: its p50 %llu ns is above the threshold\n", (unsigned long long)p50[2]);
    else { printf("  [FAIL] other-word is not separated (p50 %llu ns)\n", (unsigned long long)p50[2]); fails++; }
    printf("  [INFO] armed-after-compare: p90 %llu ns - %s (its lost wakes need a store inside the compare-to-arm window; R0542's assembly check pins the form)\n",
           (unsigned long long)p90[3], p90[3] < THRESH_NS ? "NOT separated by latency under a paced producer" : "separated");
    printf("T-WAKE-LAT: %d failure(s)\n", fails);
    return fails ? 1 : 0;
}
