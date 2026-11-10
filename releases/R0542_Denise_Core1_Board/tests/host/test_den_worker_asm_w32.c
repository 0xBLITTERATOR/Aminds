/*
 * test_den_worker_asm_w32.c - R0542 A1 (ADR-0081 Amendment A1 D18, D19, D20.3, D21.4 (iii), RATIFIED by Francesco 2026-10-12, "R0542 A1:
 * A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."; specs/denise_core1_board.md 10.6 item 10): THE W IMAGE'S WORKING DEPTH AND THE HOLD, ON THE
 * HOST, WITH THE REAL ASSEMBLY WORKER. The prototype's R3 and R4 (docs/prototype/a1_proof.out, a1r2_proof.out) made tests.
 *
 * Built twice from this one file (CMakeLists.txt, the R0542 A1 block):
 *   test_den_worker_asm_w32        linked to aminds_machine_cores_d32 (AM_CORES AM_DEN_DEPTH=32u: the W image's machine) - THE TEST;
 *   test_den_worker_asm_w32_at256  linked to aminds_machine_cores (AM_DEN_DEPTH = AM_DEN_POOL = 256: every other image's machine) - a helper
 *                                  the test runs as a child process (`run <cores> <hook> <fields>`, one RESULT line), because one
 *                                  executable cannot hold two machines of different layouts' constants.
 * Each links src/hal/rpi4/smp_den_worker.S itself, the real descriptor unit smp_den_ctx.c, and a configure-time copy of the real forced-wait
 * wrapper smp_den_worker_main_fw.c (cntpct_el0 read as cntvct_el0 - EL0 may not read the physical counter on this host - and the hold's
 * statistics of fw_hold_stats.h inserted at five counted anchors; nothing else changed). The hold's constants are the image's, in ticks of
 * the host's counter (printed: 24 MHz here, 54 MHz on the board), as A1 D19.2 says.
 *
 * The runs (State of the Art, the Kickstart ROM and the diskette read in place; 3,100 fields, the sitting's length; each in a child process):
 *   S32   the serial logged schedule at depth 32 (this executable)            S256  the same at depth 256 (the helper)
 *   H32   the cores schedule, the real worker and the hold wrapper, depth 32, no deadline hook (as T-LIVE and the prototype's R4)
 *   K32   the same WITH the host deadline hook (ADR-0080 D10.6: the worker thread's CPU time in ns, Delta_h = 1 s, Delta_lock_h = 100 ms; A1 D20.3)
 *   H256  the cores schedule with the hold wrapper at depth 256 (the helper): the necessity result, R3 (A1 Context 2)
 * The checks:
 *   (1) the depths: this executable's bus runs den_n = 32, the helper's 256;
 *   (2) S32 equals S256 (every F line's frame hash, audio hash, row hashes, samples, lines and step index; the row chain; the counts);
 *   (3) H32 equals S256, with fqw > 0 and wws > 0 (the W pair's rule, A-Q3 (c), reachable at depth 32);
 *   (4) H32's holds: some began and some ended at a full queue; none began with pub unmoved or at a lag below 4 (D19.1); every hold ended by
 *       one of the three exits;
 *   (5) K32 equals S256 with fqw > 0, and no stall (the stall record's name 0) under Delta_h;
 *   (6) H256 equals S256 with fqw == 0: at depth 256 the full-queue wait cannot run on this title whatever core 1 does (the hold ran:
 *       holds > 0, none ended at a full queue).
 * Mutants (mutate_fw_hold.sh): the hold removed (killed by (4): no hold), the hold's time bound removed (the quiet and the cap: killed by (5),
 * a stall under the deadline hook), the moved test removed (killed by (4): holds begun with pub unmoved; the quiet-ended holds rise).
 * `--only hold` runs S32 and H32 with checks (3)-(4); `--only hook` S32 and K32 with check (5) (the mutants' targets). R0542_W32_FIELDS
 * overrides the field count (development only; the test says so). A child that runs longer than 1,500 s is killed and its run fails.
 * On a host that is not aarch64 the test prints "SKIPPED: not an aarch64 host" and exits 0.
 */
#define _GNU_SOURCE
#include <stdio.h>
#if !defined(__aarch64__)
int main(void) { puts("SKIPPED: not an aarch64 host - the real assembly worker runs on the board only (R-HOST-ASM)"); return 0; }
#else
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include "aminds/am_denise.h"
#include "smp_den_ctx.h"
#include "smp_layout.h"
#include "fw_hold_stats.h"
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

fw_hold_stats_t g_fwh;
uint8_t g_smp_stack[64][16384] __attribute__((aligned(64)));   /* the slice the assembly paints (test_den_worker_asm's stand-in) */
static uint64_t g_late[64];                                       /* the late area: [SMP_L_WAKES / 8] counts the wakes */
void smp_den_worker(void);
void den_body_fw(am_cores_t *c);
void smp_den_worker_main(am_cores_t *c);
void smp_den_worker_main(am_cores_t *c) { den_body_fw(c); }      /* the assembly's one bl: the forced-wait wrapper with the hold */

static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); (void)pthread_setaffinity_np(pthread_self(), sizeof s, &s); }
static void *worker_entry(void *arg)
{
    void *top = (uint8_t *)g_smp_stack + sizeof g_smp_stack;
    (void)arg;
    pin(1);
    __asm__ volatile("mov x22, xzr\n\tmov x26, %0\n\tmov sp, %1\n\tb smp_den_worker" :: "r"(g_late), "r"(top) : "x22", "x26", "memory");
    __builtin_unreachable();
}

/* the host deadline hook (ADR-0080 D10.6 (a)): the worker thread's CPU time in ns */
static clockid_t g_wclk;
static uint64_t now_worker_cpu(void *ctx)
{
    struct timespec ts;
    (void)ctx;
    if (clock_gettime(g_wclk, &ts) != 0) return 0u;
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
#define W32_DELTA_H      1000000000ull   /* Delta_h = 1 s of the worker's CPU time (ADR-0080 D10.6 (b); rx_cores.c's RX_DELTA_H) */
#define W32_DELTA_LOCK_H  100000000ull   /* Delta_lock_h = 100 ms (rx_cores.c's default) */

typedef struct {
    int ok; unsigned depth; uint64_t digest, chain, n_line, n_sample, nfl, fqw, ww, wws, mw;
    unsigned stall; uint64_t holds, unmoved, below, by0, by1, by2, tmax, ttot, entries;
} result_t;

static am_machine_t M;
static am_present_log_t LOG;
static am_disk_medium_t MED;
static hx_rec_t REC;
static void run_child(int cores, int hook, uint64_t fields, int fd)
{
    result_t r; size_t i; uint64_t steps = 0;
    memset(&r, 0, sizeof r);
    pin(0);
    alarm(1500);                                                 /* a run that does not end is a failed run (the time-bound mutant) */
    hx_rec_init(&REC, 0);
    if (!(hx_load_rom() && hx_load_adf(0, &MED) && hx_boot(&M, hx_rom, hx_rom_len, &MED)) || !hx_attach(&M, &REC, &LOG)) goto out;
    r.depth = M.bus.den_n;
    if (cores) {
        am_cores_clock_t clk; pthread_t t;
        memset(&clk, 0, sizeof clk);
        g_den_ctx.pub = (uint64_t)(uintptr_t)&M.cores.P.pub;   /* main.c's fill: address-of only, before the release */
        g_den_ctx.repl = (uint64_t)(uintptr_t)&M.denise.replayed_serial;
        g_den_ctx.cores = (uint64_t)(uintptr_t)&M.cores;
        if (pthread_create(&t, NULL, worker_entry, NULL) != 0) goto out;
        pthread_detach(t);
        if (hook) {
            if (pthread_getcpuclockid(t, &g_wclk) != 0) goto out;
            clk.now = now_worker_cpu; clk.delta = W32_DELTA_H; clk.delta_lock = W32_DELTA_LOCK_H;
        }
        if (am_machine_cores_start(&M, &clk) != AM_OK) goto out;
    }
    while (M.bus.fields_closed < fields && steps < HX_STEP_CAP) {
        REC.step = steps;
        if (am_machine_step(&M) != AM_OK) { r.stall = M.bus.stall.name; goto out; }
        hx_after_step(&REC);
        steps++;
    }
    r.stall = M.bus.stall.name;
    if (!hx_detach(&M)) goto out;
    hx_after_step(&REC);   /* [R0555 / ADR-0085 D4.6 (c), D10.2: the driver reads after the detach, whose drain-sink delivers Denise's lag - the last F line] */
    if (cores && am_machine_cores_stop(&M) != AM_OK) goto out;
    r.digest = HX_FNV;
    for (i = 0; i < REC.nfl; i++) {
        const hx_fline_t *f = &REC.fl[i];
        r.digest = hx_fnvb(r.digest, &f->frame_hash, 8); r.digest = hx_fnvb(r.digest, &f->audio_hash, 8); r.digest = hx_fnvb(r.digest, &f->rows_hash, 8);
        r.digest = hx_fnvb(r.digest, &f->samples, 4); r.digest = hx_fnvb(r.digest, &f->lines, 4);   /* [R0555 / ADR-0085 D1.3 (c): not the step; was + &f->step] */
    }
    r.chain = REC.chain; r.n_line = REC.n_line; r.n_sample = REC.n_sample; r.nfl = REC.nfl;
    r.fqw = M.bus.fqw; r.ww = M.bus.ww; r.wws = M.bus.wait_spun[AM_CORES_W_WRAP]; r.mw = M.bus.mw;
    r.holds = __atomic_load_n(&g_fwh.holds, __ATOMIC_RELAXED); r.unmoved = __atomic_load_n(&g_fwh.unmoved, __ATOMIC_RELAXED);
    r.below = __atomic_load_n(&g_fwh.below_trig, __ATOMIC_RELAXED); r.by0 = __atomic_load_n(&g_fwh.by[0], __ATOMIC_RELAXED);
    r.by1 = __atomic_load_n(&g_fwh.by[1], __ATOMIC_RELAXED); r.by2 = __atomic_load_n(&g_fwh.by[2], __ATOMIC_RELAXED);
    r.tmax = __atomic_load_n(&g_fwh.ticks_max, __ATOMIC_RELAXED); r.ttot = __atomic_load_n(&g_fwh.ticks_total, __ATOMIC_RELAXED);
    r.entries = __atomic_load_n(&g_fwh.entries, __ATOMIC_RELAXED);
    r.ok = r.stall == 0u;
out:
    if (write(fd, &r, sizeof r) != (ssize_t)sizeof r) _exit(3);
    _exit(0);   /* the worker thread, asleep in wfe, ends with the process */
}
static result_t child(int cores, int hook, uint64_t fields)
{
    int p[2]; pid_t pid; result_t r; int st;
    memset(&r, 0, sizeof r);
    if (pipe(p) != 0) return r;
    fflush(stdout);
    pid = fork();
    if (pid == 0) { close(p[0]); run_child(cores, hook, fields, p[1]); }
    close(p[1]);
    if (read(p[0], &r, sizeof r) != (ssize_t)sizeof r) memset(&r, 0, sizeof r);
    close(p[0]);
    waitpid(pid, &st, 0);
    return r;
}

#define RFMT "RESULT ok=%d depth=%u digest=%llx chain=%llx n_line=%llu n_sample=%llu nfl=%llu fqw=%llu ww=%llu wws=%llu mw=%llu stall=%u holds=%llu unmoved=%llu below=%llu by_full=%llu by_quiet=%llu by_max=%llu tmax=%llu ttot=%llu entries=%llu"
static void print_result(const result_t *r)
{
    printf(RFMT "\n", r->ok, r->depth, (unsigned long long)r->digest, (unsigned long long)r->chain, (unsigned long long)r->n_line, (unsigned long long)r->n_sample,
           (unsigned long long)r->nfl, (unsigned long long)r->fqw, (unsigned long long)r->ww, (unsigned long long)r->wws, (unsigned long long)r->mw, r->stall,
           (unsigned long long)r->holds, (unsigned long long)r->unmoved, (unsigned long long)r->below, (unsigned long long)r->by0, (unsigned long long)r->by1,
           (unsigned long long)r->by2, (unsigned long long)r->tmax, (unsigned long long)r->ttot, (unsigned long long)r->entries);
}
__attribute__((unused)) static int parse_result(const char *l, result_t *r)
{
    unsigned long long v[19];
    int ok; unsigned depth, stall;
    memset(r, 0, sizeof *r);
    if (sscanf(l, "RESULT ok=%d depth=%u digest=%llx chain=%llx n_line=%llu n_sample=%llu nfl=%llu fqw=%llu ww=%llu wws=%llu mw=%llu stall=%u holds=%llu unmoved=%llu below=%llu by_full=%llu by_quiet=%llu by_max=%llu tmax=%llu ttot=%llu entries=%llu",
               &ok, &depth, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &stall, &v[9], &v[10], &v[11], &v[12], &v[13], &v[14], &v[15], &v[16], &v[17]) != 21) return 0;
    r->ok = ok; r->depth = depth; r->digest = v[0]; r->chain = v[1]; r->n_line = v[2]; r->n_sample = v[3]; r->nfl = v[4]; r->fqw = v[5]; r->ww = v[6]; r->wws = v[7]; r->mw = v[8];
    r->stall = stall; r->holds = v[9]; r->unmoved = v[10]; r->below = v[11]; r->by0 = v[12]; r->by1 = v[13]; r->by2 = v[14]; r->tmax = v[15]; r->ttot = v[16]; r->entries = v[17];
    return 1;
}
#ifdef R0542_AT256_EXE
static result_t helper(int cores, uint64_t fields)
{
    char cmd[1024], l[2048]; FILE *p; result_t r; int got = 0;
    memset(&r, 0, sizeof r);
    snprintf(cmd, sizeof cmd, "'%s' run %d 0 %llu", R0542_AT256_EXE, cores, (unsigned long long)fields);
    fflush(stdout);
    p = popen(cmd, "r");
    if (!p) return r;
    while (fgets(l, sizeof l, p)) if (!got && !strncmp(l, "RESULT ", 7)) got = parse_result(l, &r);
    pclose(p);
    if (!got) memset(&r, 0, sizeof r);
    return r;
}
#endif
__attribute__((unused)) static int same(const result_t *a, const result_t *b)
{
    return a->ok && b->ok && a->digest == b->digest && a->chain == b->chain && a->n_line == b->n_line && a->n_sample == b->n_sample && a->nfl == b->nfl;
}
__attribute__((unused)) static void show(const char *what, const result_t *r)
{
    printf("  %s: ok %d depth %u nfl %llu digest %016llx chain %016llx fqw %llu ww %llu wws %llu mw %llu stall %u | holds %llu (full %llu, quiet %llu, bound %llu; "
           "unmoved %llu, below-trigger %llu) longest %llu ticks, total %llu ticks, %llu entries\n", what, r->ok, r->depth, (unsigned long long)r->nfl,
           (unsigned long long)r->digest, (unsigned long long)r->chain, (unsigned long long)r->fqw, (unsigned long long)r->ww, (unsigned long long)r->wws,
           (unsigned long long)r->mw, r->stall, (unsigned long long)r->holds, (unsigned long long)r->by0, (unsigned long long)r->by1, (unsigned long long)r->by2,
           (unsigned long long)r->unmoved, (unsigned long long)r->below, (unsigned long long)r->tmax, (unsigned long long)r->ttot, (unsigned long long)r->entries);
}

int main(int argc, char **argv)
{
    uint64_t fields = 3100u, frq;
    const char *env = getenv("R0542_W32_FIELDS");
    const char *only = (argc > 2 && !strcmp(argv[1], "--only")) ? argv[2] : NULL;
    if (env && *env) fields = strtoull(env, NULL, 10);
    if (argc == 5 && !strcmp(argv[1], "run")) {   /* the helper's mode: one run, one RESULT line */
        result_t r = child(atoi(argv[2]), atoi(argv[3]), strtoull(argv[4], NULL, 10));
        print_result(&r);
        return r.ok ? 0 : 1;
    }
#ifndef R0542_AT256_EXE
    (void)only; (void)frq; (void)fields;
    puts("usage: test_den_worker_asm_w32_at256 run <cores 0|1> <hook 0|1> <fields> (the helper of test_den_worker_asm_w32)");
    return 2;
#else
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(frq));
    printf("=== R0542 A1 test_den_worker_asm_w32: the W image's working depth (AM_DEN_DEPTH = %u) and the hold, the real smp_den_worker.S, State of the Art, %llu fields%s; "
           "counter %llu Hz (the hold's constants are the image's ticks: trigger 4, quiet 10,800, bound 270,000); the wrapper is a configure-time copy with cntvct_el0 "
           "and the hold's statistics (fw_hold_stats.h) ===\n", (unsigned)AM_DEN_DEPTH, (unsigned long long)fields,
           env && *env ? " (R0542_W32_FIELDS: NOT the test's 3,100)" : "", (unsigned long long)frq);
    if (sysconf(_SC_NPROCESSORS_ONLN) < 2) { puts("INVALID: fewer than two CPUs"); return 2; }
    HX_CHECK(AM_DEN_DEPTH == 32u, "this executable is built at the W image's depth: AM_DEN_DEPTH = %u (want 32)", (unsigned)AM_DEN_DEPTH);
    {
        result_t s32 = child(0, 0, fields), h32, k32, s256, h256;
        memset(&h32, 0, sizeof h32); memset(&k32, 0, sizeof k32); memset(&s256, 0, sizeof s256); memset(&h256, 0, sizeof h256);
        show("S32 (serial, depth 32)", &s32);
        HX_CHECK(s32.ok && s32.depth == 32u && s32.nfl == fields, "(1) the serial run at depth 32: the bus runs den_n = %u records (want 32), %llu F lines", s32.depth, (unsigned long long)s32.nfl);
        if (!only || !strcmp(only, "hold")) {
            h32 = child(1, 0, fields);
            show("H32 (cores, the hold, depth 32, no deadline hook)", &h32);
            /* [R0555 / ADR-0085 D10.4, Amends row 21 (his answer, the page's Q3 a, 2026-11-09): the forced-wait pair is valid if fqw > 0; wws is 0 by
             * construction (no wrap wait, D3.3). Amended where it lives. Was: fqw > 0 and wws > 0.] */
            HX_CHECK(same(&h32, &s32) && h32.fqw > 0u,
                     "(3) the real worker with the hold at depth 32: every F line, the row chain and the counts equal the serial run's, fqw %llu > 0 (wws %llu, 0 by construction)",
                     (unsigned long long)h32.fqw, (unsigned long long)h32.wws);
            HX_CHECK(h32.ok && h32.holds > 0u && h32.by0 > 0u, "(4a) the hold ran and filled the queue: %llu holds, %llu ended at a full queue",
                     (unsigned long long)h32.holds, (unsigned long long)h32.by0);
            HX_CHECK(h32.ok && h32.unmoved == 0u && h32.below == 0u,
                     "(4b) every hold began with pub moved since the previous iteration and at a lag of at least 4 (D19.1): %llu began unmoved, %llu below the trigger (want 0, 0); %llu ended by the quiet rule",
                     (unsigned long long)h32.unmoved, (unsigned long long)h32.below, (unsigned long long)h32.by1);
            HX_CHECK(h32.ok && h32.by0 + h32.by1 + h32.by2 == h32.holds, "(4c) every hold ended by one of the three exits: %llu + %llu + %llu = %llu",
                     (unsigned long long)h32.by0, (unsigned long long)h32.by1, (unsigned long long)h32.by2, (unsigned long long)h32.holds);
        }
        if (!only || !strcmp(only, "hook")) {
            k32 = child(1, 1, fields);
            show("K32 (cores, the hold, depth 32, the deadline hook Delta_h = 1 s)", &k32);
            HX_CHECK(k32.stall == 0u, "(5a) under the host deadline hook no wait stalled (stall name %u%s%s)", k32.stall, k32.stall ? ", wait=" : "",
                     k32.stall ? am_cores_wait_name(k32.stall) : "");
            HX_CHECK(same(&k32, &s32) && k32.fqw > 0u, "(5b) with the hook: every F line, the row chain and the counts equal the serial run's, fqw %llu > 0", (unsigned long long)k32.fqw);
        }
        if (!only) {
            s256 = helper(0, fields);
            show("S256 (serial, depth 256: the helper)", &s256);
            HX_CHECK(s256.ok && s256.depth == 256u, "(1) the helper's bus runs den_n = %u records (want 256)", s256.depth);
            HX_CHECK(same(&s32, &s256), "(2) the serial run at depth 32 equals the serial run at depth 256 (digest %016llx, chain %016llx)",
                     (unsigned long long)s256.digest, (unsigned long long)s256.chain);
            HX_CHECK(same(&h32, &s256), "(3') the hold at depth 32 equals the serial run at depth 256");
            h256 = helper(1, fields);
            show("H256 (cores, the hold, depth 256: the helper)", &h256);
            /* [R0555 / ADR-0085 D3, D4 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): with the merge's per-line wait and the field-end wait
             * gone, Denise may lag up to the queue's depth, so the hold now fills the queue at depth 256 as well - the necessity (6) asserted
             * (ADR-0081 A1 D18's reason for the depth of 32) rested on v2.1's two waits. Amended where it lives to the v2.2 fact; whether the W
             * image still needs its depth of 32 is not decided here (the implementation notes). Was: fqw == 0 and no hold ended at a full queue.] */
            HX_CHECK(same(&h256, &s256) && h256.fqw > 0u,
                     "(6) under ADR-0085 the hold fills the queue at depth 256 too - fqw %llu (v2.1: 0), every F line equal", (unsigned long long)h256.fqw);
            HX_CHECK(h256.ok && h256.holds > 0u && h256.by0 > 0u, "(6') at depth 256 the hold ran (%llu holds) and %llu ended at a full queue (v2.1: none)",
                     (unsigned long long)h256.holds, (unsigned long long)h256.by0);
        }
    }
    return hx_finish("test_den_worker_asm_w32");
#endif
}
#endif
