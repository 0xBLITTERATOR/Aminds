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

int main(int argc, char **argv)
{
    unsigned i, nl = (argc > 1) ? (unsigned)atoi(argv[1]) : 40000u;
    pthread_t t[3];
    smp_bar_ring_t ring = {
        (uint64_t)(uintptr_t)&g_rec[0], (uint64_t)(uintptr_t)&g_rec[1],
        offsetof(am_den_record_t, serial), offsetof(am_den_record_t, n), offsetof(am_den_record_t, n_words),
        offsetof(am_den_record_t, e), sizeof g_rec[0].e[0], offsetof(am_den_record_t, words), sizeof g_rec[0].words[0],
        AM_DEN_ENTRY_CAP, AM_DEN_WORDS_CAP, offsetof(am_den_record_t, words) + sizeof g_rec[0].words, sizeof(am_den_record_t), 0u, 0u, 0u };
    signal(SIGALRM, on_alarm); alarm(120);
    pin(0);
    for (i = 0; i < 3; i++) { g_w[i].idx = i; g_w[i].late = &g_late[i][0]; }
    /* x26 is the late area base: the wake counter is at +SMP_L_WAKES (0x40) */
    for (i = 0; i < 3; i++) { pthread_create(&t[i], NULL, wthr, &g_w[i]); }
    usleep(20000);
    smp_bar_register_ring(&ring);
    smp_bar_part_a(1);
    /* Part B: fake lines of ~20 us of "machine work"; a field every 312 lines; a status line every 250 fields' worth is too long: every 40 fields */
    {
        uint64_t serial = 100, fields = 0;
        for (i = 0; i < nl; i++) {
            unsigned f = ((i + 1) % 312u) == 0u;
            uint64_t t0 = bar_cnt();
            serial++;
            g_rec[serial & 1u].serial = serial - 1u;       /* the closed record: slot of serial-1 */
            g_rec[serial & 1u].n = (uint16_t)(5u + (i % 40u)); g_rec[serial & 1u].n_words = (uint16_t)(i % 7u);
            while (bar_cnt() - t0 < 300u) { }              /* ~12 us of 24 MHz ticks */
            smp_bar_boundary(serial, f);
            if (f) { fields++; if (fields % 64u == 0u) { printf("[window at field %llu]", (unsigned long long)fields); smp_bar_status_field(); puts(""); } }
        }
    }
    puts("done");
    return 0;
}
