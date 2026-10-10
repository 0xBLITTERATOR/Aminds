/* R0536 Gate 1 revision 2 - NON-NORMATIVE prototype of test T11 (specs/barrier_instrument.md 5.3; ADR-0075 O8).
 * Origin: the blind Gate 2 reviewer's scratch harness g2race/race.c (docs/gate2_blind_review_1.md, BL-1), copied VERBATIM up to
 * run() - its first regime pair is the reviewer's measurement, unchanged - and extended with run_cons(): a static ring and an
 * argument that hits on even sequences and misses on odd ones, so the acknowledgement of round s must carry miss bit == s & 1.
 * It runs the REAL smp_bar.c and the REAL smp_bar_worker.S (assembled with -Dcntpct_el0=cntvct_el0) over pthreads, aarch64 only.
 * Build (from a directory holding the code under test; INC = -I<that dir> -I include -I src/hal/rpi4):
 *   gcc -O2 -DAMINDS_SMP_BARRIER=1 -DAMINDS_SMP=1 $INC -c live_pipelined.c -o lp.o
 *   gcc -c -x assembler-with-cpp -Dcntpct_el0=cntvct_el0 -DAMINDS_SMP_BARRIER=1 $INC smp_bar_worker.S -o w.o
 *   gcc lp.o w.o -lpthread -o live_pipelined && ./live_pipelined 200000
 * Results on revision 1's and revision 2's code and on the mutants U13-U15: specs/barrier_instrument.md 4.2 item 7. */
/* host harness (scratch): runs the REAL smp_bar.c and the REAL smp_bar_worker.S on this aarch64 host, workers as pthreads. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <signal.h>
#include "aminds/am_denise.h"

static inline uint64_t bar_cyc(void) { uint64_t v; __asm__ volatile("isb\n\tmrs %0, cntvct_el0\n\tisb" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_cnt(void) { uint64_t v; __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_freq(void) { uint64_t v; __asm__ volatile("mrs %0, cntfrq_el0"  : "=r"(v)); return v; }
static inline uint64_t bar_isar0(void){ uint64_t v; __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(v)); return v; }
static inline uint64_t bar_ctr(void)  { uint64_t v; __asm__ volatile("mrs %0, ctr_el0" : "=r"(v)); return v; }
static inline uint64_t bar_ldar(uintptr_t a) { uint64_t v; __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_stlr(uintptr_t a, uint64_t v) { __asm__ volatile("stlr %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline uint64_t bar_ldr(uintptr_t a)  { uint64_t v; __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_str(uintptr_t a, uint64_t v)  { __asm__ volatile("str %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline void     bar_dmb_ish(void) { __asm__ volatile("dmb ish" ::: "memory"); }
static inline void     bar_dsb_ish(void) { __asm__ volatile("dsb ish" ::: "memory"); }
static inline void     bar_sev_insn(void){ __asm__ volatile("sev" ::: "memory"); }
#define BAR_HOST_SEAM 1

/* stubs for what smp_bar.c links against */
void uart0_puts(const char *s) { fputs(s, stdout); }
void uart0_tx_flush(void) { fflush(stdout); }
uint64_t am_pmu_rpi4_cycles_sync(void) { return bar_cyc(); }
static unsigned g_usable = 7u;
unsigned smp_rpi4_usable_mask(void) { return g_usable; }

#include "smp_bar.c"

extern void host_worker_entry(void *);
__asm__(".text\n.global host_worker_entry\nhost_worker_entry:\n  ldr x22,[x0]\n  ldr x26,[x0,#8]\n  b smp_bar_worker\n");
typedef struct { uint64_t idx; uint64_t *late; } warg_t;
static warg_t g_w[3];
static uint64_t g_late[3][32] __attribute__((aligned(64)));

static am_den_record_t g_rec[2];

static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); pthread_setaffinity_np(pthread_self(), sizeof s, &s); }
static void *wthr(void *a) { warg_t *w = a; pin((int)(w->idx + 1)); host_worker_entry(w); return NULL; }

static void on_alarm(int s) { (void)s; puts("WATCHDOG: hang"); fflush(stdout); _exit(3); }



/* (1) the reviewer's measurement, unchanged: x_d==0 vs x_d>0 over rounds whose acknowledgement core 0 sampled */
static void run(const char *tag, int pipelined, unsigned iters)
{
    unsigned i, z = 0, nz = 0; uint64_t w;
    unsigned n = 1u;
    for (i = 0; i < iters; i++) {
        uint64_t p = ++g_bar.seqn[n];
        g_rec[p & 1u].serial = p; g_rec[p & 1u].n = 320; g_rec[p & 1u].n_words = 320;
        bar_publish(n, p, BAR_CMD_STREAM, p, BAR_MODE_MON);
        if (bar_wait(n, pipelined ? p - 1u : p, g_bar.freq, BAR_MODE_MON, &w) != 0) { puts("timeout"); exit(2); }
        if (i > 16 && (uint32_t)w != (uint32_t)g_bar.seen[n]) {
            g_bar.seen[n] = w;
            if (bar_xd_of(w) == 0u) z++; else nz++;
        }
    }
    (void)bar_wait(n, g_bar.seqn[n], g_bar.freq, BAR_MODE_MON, &w);
    printf("%-46s x_d==0: %6u  x_d>0: %6u\n", tag, z, nz);
}

/* (2) payload consistency (R0536 rev. 2, T11's shape): the ring is static (slot 0 serial 1000, slot 1 serial 1001, full records);
 * round p's A0 is a serial that HITS (1000 + (p>>1 & 1)) when p is even and one that MISSES when p is odd, so the miss bit of the
 * acknowledgement of round s must equal s & 1. A round acknowledged with the other bit read another round's A0. */
static void run_cons(const char *tag, int pipelined, unsigned iters)
{
    unsigned i, sampled = 0, bad = 0, z = 0; uint64_t w;
    unsigned n = 1u;
    g_rec[0].serial = 1000; g_rec[1].serial = 1001;
    g_rec[0].n = g_rec[1].n = 320; g_rec[0].n_words = g_rec[1].n_words = 320;
    for (i = 0; i < iters; i++) {
        uint64_t p = ++g_bar.seqn[n];
        const uint64_t a0 = (p & 1u) ? (0xDEAD00000000ull + p) : (1000u + ((p >> 1) & 1u));
        bar_publish(n, p, BAR_CMD_STREAM, a0, BAR_MODE_MON);
        if (bar_wait(n, pipelined ? p - 1u : p, g_bar.freq, BAR_MODE_MON, &w) != 0) { puts("timeout"); exit(2); }
        if (i > 16 && (uint32_t)w != (uint32_t)g_bar.seen[n]) {
            g_bar.seen[n] = w;
            sampled++;
            if (bar_ms_of(w) != ((uint32_t)w & 1u)) bad++;
            if (bar_xd_of(w) == 0u) z++;
        }
    }
    (void)bar_wait(n, g_bar.seqn[n], g_bar.freq, BAR_MODE_MON, &w);
    printf("%-46s sampled: %6u  payload-inconsistent: %6u  x_d==0: %6u\n", tag, sampled, bad, z);
}

int main(int argc, char **argv)
{
    unsigned i, iters = (argc > 1) ? (unsigned)atoi(argv[1]) : 200000u; pthread_t t[3];
    smp_bar_ring_t ring = {
        (uint64_t)(uintptr_t)&g_rec[0], (uint64_t)(uintptr_t)&g_rec[1],
        offsetof(am_den_record_t, serial), offsetof(am_den_record_t, n), offsetof(am_den_record_t, n_words),
        offsetof(am_den_record_t, e), sizeof g_rec[0].e[0], offsetof(am_den_record_t, words), sizeof g_rec[0].words[0],
        AM_DEN_ENTRY_CAP, AM_DEN_WORDS_CAP, offsetof(am_den_record_t, words) + sizeof g_rec[0].words, sizeof(am_den_record_t), 0u, 0u, 0u };
    signal(SIGALRM, on_alarm); alarm(300);
    pin(0);
    for (i = 0; i < 3; i++) { g_w[i].idx = i; g_w[i].late = &g_late[i][0]; }
    for (i = 0; i < 3; i++) { pthread_create(&t[i], NULL, wthr, &g_w[i]); }
    usleep(20000);
    smp_bar_register_ring(&ring);
    g_bar.freq = bar_freq(); g_bar.mask = 7u; g_bar.ring_ok = 1;
    run("non-pipelined (wait for ack p)", 0, iters);
    run("pipelined (wait for ack p-1, as bar_shadow)", 1, iters);
    run_cons("consistency, non-pipelined", 0, iters);
    run_cons("consistency, pipelined (as bar_shadow)", 1, iters);
    return 0;
}
