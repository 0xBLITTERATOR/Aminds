/*
 * live_bar.c -- R0536 (specs/barrier_instrument.md 5.3, T10): the REAL worker (smp_bar_worker.S) and the REAL core-0 side (smp_bar.c), on this
 * aarch64 host, the three workers as pthreads pinned to CPUs 1-3 and core 0 on CPU 0. From Gate 1's prototype docs/prototype/host_bar.c.
 *
 * The bounds are relaxed through the bar_freq() seam, which returns the counter's frequency x 100 (Part A's bound becomes 200 ms, the shadow's
 * 10 ms at 24 MHz): a host scheduler can deschedule a worker for milliseconds, which the board's parked cores never are. The code is not
 * edited. Part A runs whole (18 variants with three workers); Part B runs 20,000 boundaries on a real am_den_record_t ring, 312 lines a field,
 * about 12 us of fake machine work a line, the closed record written into the slot of serial - 1 as the bus does; the window is checked at
 * field 64, before smp_bar_status_field() prints and resets it.
 *
 * Asserted (T10): 18 variant lines, each a B2 line with chk=0 (or chk=- for ping) and to=0, no void line; at the status: to=0 for both ON
 * classes, dead=0x0, ms <= rd/100 for each ON class, rl rounds > 0; dead=0x0 at the end. Exit 0 pass, 1 fail, 3 watchdog.
 * Build (run_unit_tests.sh): cc -O2 -DAMINDS_SMP=1 -DAMINDS_SMP_BARRIER=1 -I<src> -I<include> -c live_bar.c; the worker assembled with
 * -Dcntpct_el0=cntvct_el0 (EL0 reads the virtual count); linked with -lpthread.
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

static inline uint64_t bar_cyc(void) { uint64_t v; __asm__ volatile("isb\n\tmrs %0, cntvct_el0\n\tisb" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_cnt(void) { uint64_t v; __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_freq(void) { uint64_t v; __asm__ volatile("mrs %0, cntfrq_el0"  : "=r"(v)); return v * 100u; }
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

static char   g_out[1u << 16];
static size_t g_nout;
void uart0_puts(const char *s) { size_t k = strlen(s); fputs(s, stdout); if (g_nout + k < sizeof g_out) { memcpy(g_out + g_nout, s, k); g_nout += k; g_out[g_nout] = '\0'; } }
void uart0_tx_flush(void) { fflush(stdout); }
uint64_t am_pmu_rpi4_cycles_sync(void) { return bar_cyc(); }
unsigned smp_rpi4_usable_mask(void) { return 7u; }

#include "smp_bar.c"

extern void host_worker_entry(void *);
__asm__(".text\n.global host_worker_entry\nhost_worker_entry:\n  ldr x22,[x0]\n  ldr x26,[x0,#8]\n  b smp_bar_worker\n");
typedef struct { uint64_t idx; uint64_t *late; } warg_t;
static warg_t g_w[3];
static uint64_t g_late[3][32] __attribute__((aligned(64)));   /* x26: the late area; the wake counter at +SMP_L_WAKES */
static am_den_record_t g_rec[2];

static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); pthread_setaffinity_np(pthread_self(), sizeof s, &s); }
static void *wthr(void *a) { warg_t *w = a; pin((int)(w->idx + 1)); host_worker_entry(w); return NULL; }
static void on_alarm(int s) { (void)s; puts("WATCHDOG: hang"); fflush(stdout); _exit(3); }

int main(int argc, char **argv)
{
    unsigned i, nb = (argc > 1) ? (unsigned)atoi(argv[1]) : 20000u, fail = 0u, nvar = 0u, nvoid = 0u, nbad = 0u, nstat = 0u;
    pthread_t t[3];
    char *s, *e;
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
    smp_bar_part_a(1);
    for (s = g_out; *s; s = *e ? e + 1 : e) {                  /* Part A's lines */
        e = strchr(s, '\n'); if (!e) { e = s + strlen(s); }
        if (strncmp(s, "[BAR] A ", 8) != 0 || strncmp(s, "[BAR] A id ", 11) == 0) { continue; }
        nvar++;
        if (memmem(s, (size_t)(e - s), " void ", 6)) { nvoid++; continue; }
        if (!(memmem(s, (size_t)(e - s), " chk=0 ", 7) || memmem(s, (size_t)(e - s), " chk=- ", 7)) || (e - s) < 5 || memcmp(e - 5, " to=0", 5) != 0) { nbad++; }
    }
    printf("T10 Part A: %u variant lines, %u void, %u with chk != 0 or to != 0\n", nvar, nvoid, nbad);
    if (nvar != 18u || nvoid || nbad) { fail = 1u; }
    {
        uint64_t serial = 100, fields = 0;

        for (i = 0; i < nb; i++) {
            const unsigned f = ((i + 1) % 312u) == 0u;
            const uint64_t t0 = bar_cnt();

            serial++;
            g_rec[serial & 1u].serial = serial - 1u;              /* the closed record: the slot of serial - 1 */
            g_rec[serial & 1u].n = (uint16_t)(5u + (i % 40u));
            g_rec[serial & 1u].n_words = (uint16_t)(i % 7u);
            while (bar_cnt() - t0 < 300u) { }                      /* ~12 us of 24 MHz ticks of fake machine work */
            smp_bar_boundary(serial, f);
            if (f && ++fields % 64u == 0u) {
                const int ok = g_bar.to[BAR_CLS_K1] == 0u && g_bar.to[BAR_CLS_K3] == 0u && g_bar.dead == 0u && g_bar.nlr > 0u &&
                               g_bar.ms[BAR_CLS_K1] * 100u <= g_bar.rd[BAR_CLS_K1] && g_bar.ms[BAR_CLS_K3] * 100u <= g_bar.rd[BAR_CLS_K3];
                nstat++;
                printf("T10 window at field %llu: to=%llu/%llu dead=0x%X ms/rd 1=%llu/%llu 3=%llu/%llu rl=%llu/%llu %s\n", (unsigned long long)fields,
                       (unsigned long long)g_bar.to[BAR_CLS_K1], (unsigned long long)g_bar.to[BAR_CLS_K3], g_bar.dead,
                       (unsigned long long)g_bar.ms[BAR_CLS_K1], (unsigned long long)g_bar.rd[BAR_CLS_K1],
                       (unsigned long long)g_bar.ms[BAR_CLS_K3], (unsigned long long)g_bar.rd[BAR_CLS_K3],
                       (unsigned long long)g_bar.nls, (unsigned long long)g_bar.nlr, ok ? "ok" : "BAD");
                if (!ok) { fail = 1u; }
                smp_bar_status_field();
                puts("");
            }
        }
    }
    if (nstat == 0u || g_bar.dead != 0u) { fail = 1u; }
    printf("T10 %s: Part A 18 lines chk=0 to=0; %u window(s) checked; dead=0x%X at the end\n", fail ? "FAIL" : "PASS", nstat, g_bar.dead);
    fflush(stdout);
    _exit(fail ? 1 : 0);
}
