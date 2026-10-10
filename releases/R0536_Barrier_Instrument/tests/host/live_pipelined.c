/*
 * live_pipelined.c -- R0536 (specs/barrier_instrument.md 5.3, T11; ADR-0075 O8). From Gate 1 revision 3's prototype
 * docs/prototype/live_pipelined.c (the blind Gate 2 reviewer's harness g2race/race.c, extended with the period-4 oracle of attempt 2's C-A),
 * with the specification's assertions added. It runs the REAL smp_bar.c and the REAL smp_bar_worker.S on this aarch64 host, workers as
 * pthreads, 200,000 back-to-back STREAM rounds to one worker per regime, each publish followed by a wait for the PREVIOUS sequence only, as
 * bar_shadow does.
 *
 *   (i)   x_d on full records whose slot serial is the round's: pipelined, x_d = 0 in under 1 % of the sampled rounds;
 *   (ii)  the period-4 oracle on a static ring (slot 0 serial 1000, n = n_words = 320; slot 1 serial 1001, n = n_words = 10); round p's A0 by
 *         p mod 4: 0 -> 1000, 1 -> a miss, 2 -> 1001, 3 -> a miss. A NON-pipelined warm-up (4,000 rounds) learns the lines read per residue
 *         and exits 4 unless the two even residues are learned and differ. For every sampled acknowledgement of the lag-T11_LAG regime (1:
 *         bar_shadow's wait for p - 1): miss bit == s & 1, and for even s lines read == the value learned for s mod 4. 0 inconsistent;
 *   (iii) the same oracle through the REAL bar_shadow (smp_bar_boundary, class 1, no field boundary): 0 inconsistent;
 *   (iv)  the positive control U19: regime (ii) with core 0's wait lagged to p - 2 (O8's precondition broken in the harness) must be flagged
 *         (at least one inconsistent acknowledgement); repeated up to five times before the oracle is called blind.
 * The lag-0 regime (not pipelined) is reported. Exit 0 pass, 1 fail, 3 watchdog, 4 the warm-up's check (U15's kill).
 * T11_LAG is the harness's own wait lag for regime (ii) - the mutation runner's U19 sets it to 2.
 */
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

#ifndef T11_LAG
#define T11_LAG 1u
#endif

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

void uart0_puts(const char *s) { fputs(s, stdout); }
void uart0_tx_flush(void) { fflush(stdout); }
uint64_t am_pmu_rpi4_cycles_sync(void) { return bar_cyc(); }
unsigned smp_rpi4_usable_mask(void) { return 7u; }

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

/* (i) the reviewer's measurement: x_d == 0 vs x_d > 0 over rounds whose acknowledgement core 0 sampled */
static void run(const char *tag, int pipelined, unsigned iters, unsigned *z_out, unsigned *nz_out)
{
    unsigned i, z = 0, nz = 0, n = 1u;
    uint64_t w;

    for (i = 0; i < iters; i++) {
        uint64_t p = ++g_bar.seqn[n];
        g_rec[p & 1u].serial = p; g_rec[p & 1u].n = 320; g_rec[p & 1u].n_words = 320;
        bar_publish(n, p, BAR_CMD_STREAM, p, BAR_MODE_MON);
        if (bar_wait(n, pipelined ? p - 1u : p, g_bar.freq, BAR_MODE_MON, &w) != 0) { puts("timeout"); _exit(2); }
        if (i > 16 && (uint32_t)w != (uint32_t)g_bar.seen[n]) {
            g_bar.seen[n] = w;
            if (bar_xd_of(w) == 0u) z++; else nz++;
        }
    }
    (void)bar_wait(n, g_bar.seqn[n], g_bar.freq, BAR_MODE_MON, &w);
    printf("T11 %-46s x_d==0: %6u  x_d>0: %6u\n", tag, z, nz);
    *z_out = z; *nz_out = nz;
}

/* (ii) the period-4 oracle */
static uint64_t g_nl_exp[4];
static void pay_a0(uint64_t p, uint64_t *a0)
{
    switch (p & 3u) { case 0: *a0 = 1000u; break; case 2: *a0 = 1001u; break; default: *a0 = 0xDEAD00000000ull + p; }
}
static void ring_setup(void)
{
    g_rec[0].serial = 1000; g_rec[1].serial = 1001;
    g_rec[0].n = g_rec[0].n_words = 320; g_rec[1].n = g_rec[1].n_words = 10;
}
static void learn_nl(void)
{
    unsigned i, n = 1u;
    uint64_t w;

    ring_setup();
    for (i = 0; i < 4000u; i++) {
        uint64_t p = ++g_bar.seqn[n], a0;
        pay_a0(p, &a0);
        bar_publish(n, p, BAR_CMD_STREAM, a0, BAR_MODE_MON);
        if (bar_wait(n, p, g_bar.freq, BAR_MODE_MON, &w) != 0) { puts("timeout"); _exit(2); }
        g_bar.seen[n] = w;
        if (i > 16) g_nl_exp[(uint32_t)w & 3u] = bar_nl_of(w);
    }
    printf("T11 learned (non-pipelined warm-up): lines read for s mod 4 = 0: %llu, 2: %llu\n", (unsigned long long)g_nl_exp[0], (unsigned long long)g_nl_exp[2]);
    if (g_nl_exp[0] == 0u || g_nl_exp[2] == 0u || g_nl_exp[0] == g_nl_exp[2]) {
        puts("T11 FAIL: the non-pipelined warm-up could not tell the two hit residues apart (a round read another round's payload, or the oracle is blind)");
        fflush(stdout);
        _exit(4);
    }
}
static unsigned run_cons(const char *tag, unsigned lag, unsigned iters)
{
    unsigned i, sampled = 0, bad_miss = 0, bad_nl = 0, z = 0, n = 1u;
    uint64_t w;

    ring_setup();
    for (i = 0; i < iters; i++) {
        uint64_t p = ++g_bar.seqn[n], a0;
        pay_a0(p, &a0);
        bar_publish(n, p, BAR_CMD_STREAM, a0, BAR_MODE_MON);
        if (lag == 0u || p > lag) { if (bar_wait(n, p - lag, g_bar.freq, BAR_MODE_MON, &w) != 0) { puts("timeout"); _exit(2); } }
        else w = bar_ldar(bar_ack(n));
        if ((uint32_t)w != (uint32_t)g_bar.seen[n] && (uint32_t)w != 0u) {
            const unsigned r = (uint32_t)w & 3u;
            g_bar.seen[n] = w;
            sampled++;
            if (bar_ms_of(w) != (r & 1u)) bad_miss++;
            if (!(r & 1u) && bar_nl_of(w) != g_nl_exp[r]) bad_nl++;
            if (bar_xd_of(w) == 0u) z++;
        }
    }
    (void)bar_wait(n, g_bar.seqn[n], g_bar.freq, BAR_MODE_MON, &w);
    printf("T11 %-46s sampled: %6u  miss-bit bad: %5u  lines bad: %5u  inconsistent: %5u  x_d==0: %6u\n", tag, sampled, bad_miss, bad_nl,
           bad_miss + bad_nl, z);
    return bad_miss + bad_nl;
}

/* (iii) the same oracle through the REAL bar_shadow (smp_bar_boundary, class 1 = schedule index 7, no field boundary) */
static unsigned run_shadow(const char *tag, unsigned iters)
{
    unsigned i, sampled = 0, bad_miss = 0, bad_nl = 0, n = 1u;
    uint64_t w, seen = 0;

    ring_setup();
    g_bar.b_on = 1; g_bar.mask = 1u; g_bar.dead = 0; g_bar.tmo_b = g_bar.freq / 100u; g_bar.fields = 7;
    for (i = 0; i < iters; i++) {
        uint64_t p = g_bar.seqn[n] + 1u, a;
        pay_a0(p, &a);
        smp_bar_boundary(a + 1u, 0u);               /* the boundary sends serial - 1 = a */
        if (g_bar.dead) { printf("T11 %s: worker dead at %u\n", tag, i); return 1000000u; }
        w = bar_ldar(bar_ack(n));
        if ((uint32_t)w != (uint32_t)seen && (uint32_t)w != 0u) {
            const unsigned r = (uint32_t)w & 3u;
            seen = w;
            sampled++;
            if (bar_ms_of(w) != (r & 1u)) bad_miss++;
            if (!(r & 1u) && bar_nl_of(w) != g_nl_exp[r]) bad_nl++;
        }
    }
    printf("T11 %-46s sampled: %6u  miss-bit bad: %5u  lines bad: %5u  inconsistent: %5u  to=%llu\n", tag, sampled, bad_miss, bad_nl,
           bad_miss + bad_nl, (unsigned long long)g_bar.to[BAR_CLS_K1]);
    return bad_miss + bad_nl;
}

int main(int argc, char **argv)
{
    unsigned i, iters = (argc > 1) ? (unsigned)atoi(argv[1]) : 200000u, z, nz, z0, nz0, c0, c1, c3, c4 = 0u, tries = 0u, fail = 0u;
    pthread_t t[3];
    const smp_bar_ring_t ring = {
        (uint64_t)(uintptr_t)&g_rec[0], (uint64_t)(uintptr_t)&g_rec[1],
        offsetof(am_den_record_t, serial), offsetof(am_den_record_t, n), offsetof(am_den_record_t, n_words),
        offsetof(am_den_record_t, e), sizeof g_rec[0].e[0], offsetof(am_den_record_t, words), sizeof g_rec[0].words[0],
        AM_DEN_ENTRY_CAP, AM_DEN_WORDS_CAP, offsetof(am_den_record_t, words) + sizeof g_rec[0].words, sizeof(am_den_record_t), 0u, 0u, 0u };

    signal(SIGALRM, on_alarm); alarm(110);
    pin(0);
    for (i = 0; i < 3; i++) { g_w[i].idx = i; g_w[i].late = &g_late[i][0]; pthread_create(&t[i], NULL, wthr, &g_w[i]); }
    usleep(20000);
    smp_bar_register_ring(&ring);
    g_bar.freq = bar_freq(); g_bar.mask = 7u; g_bar.ring_ok = 1;
    run("(i) non-pipelined (wait for ack p)", 0, iters, &z0, &nz0);
    run("(i) pipelined (wait for ack p-1, as bar_shadow)", 1, iters, &z, &nz);
    learn_nl();
    c0 = run_cons("lag 0, non-pipelined (reported)", 0, iters);
    c1 = run_cons(T11_LAG == 1u ? "(ii) period-4, lag 1 (as bar_shadow)" : "(ii) period-4, lag T11_LAG (MUTATED)", T11_LAG, iters);
    c3 = run_shadow("(iii) period-4, real bar_shadow", iters);
    while (tries < 5u && c4 == 0u) {
        tries++;
        c4 = run_cons("(iv) U19 control: wait lagged to p-2", 2u, iters);
    }
    (void)c0;
    printf("T11 (i)   pipelined x_d == 0 in %u of %u sampled rounds (%s 1 %%)\n", z, z + nz, (100u * z < z + nz) ? "under" : "NOT under");
    printf("T11 (ii)  %u inconsistent (want 0)\n", c1);
    printf("T11 (iii) %u inconsistent (want 0)\n", c3);
    printf("T11 (iv)  the control flagged %u inconsistent in run %u of at most 5 (want > 0)\n", c4, tries);
    if (!(100u * z < z + nz) || z + nz == 0u) { fail = 1u; }
    if (c1 != 0u || c3 != 0u) { fail = 1u; }
    if (c4 == 0u) { fail = 1u; puts("T11: the positive control U19 read 0 in five runs - the oracle is blind"); }
    printf("T11 %s\n", fail ? "FAIL" : "PASS");
    fflush(stdout);
    _exit(fail ? 1 : 0);
}
