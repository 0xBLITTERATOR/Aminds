/*
 * test_den_worker_asm.c - R0542 (ADR-0081 D2, D3, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
 * specs/denise_core1_board.md 2.3; ADR-0080 D15.7, R0536's precedent of the worker assembled for the host; R-HOST-ASM): THE REAL ASSEMBLY
 * WORKER ON THE HOST. It links src/hal/rpi4/smp_den_worker.S itself (not a copy), the real descriptor unit smp_den_ctx.c, and the wrapper
 * bodies: the real neutral wrapper smp_den_worker_main.c and the real forced-wait wrapper smp_den_worker_main_fw.c, each compiled with its
 * entry renamed (-Dsmp_den_worker_main=...) so that this file's smp_den_worker_main - the symbol the assembly's one bl reaches - can call
 * either. The forced-wait unit is compiled from a configure-time copy in which `cntpct_el0` is replaced by `cntvct_el0` and nothing else:
 * EL0 may not read the physical counter on this host (SIGILL, observed at Gate 3), the virtual counter runs at the same frequency; the
 * substitution is the build's (CMakeLists.txt, R0542 block) and counted there. R0542 Part B (N9): and the real K wrapper smp_den_worker_main_k.c,
 * compiled with its entry renamed (den_body_k) and the PMU pair stubbed here; after each K run the K cell must hold every replay.
 * [Annotated by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."),
 * D21.4 (ii): the forced-wait body is now the wrapper WITH THE HOLD, run here at depth 256 (aminds_machine_cores, unchanged): its fqw, ww, wws
 * and mw are printed, not asserted, so no assertion of this file changes. The depth-32 runs and the hold's own checks are
 * test_den_worker_asm_w32.c's.]
 *
 * The worker thread enters the assembly as core 1 enters it from smp_idle: x22 = 0 (the stack index), x26 = a scratch late area (its
 * SMP_L_WAKES word counts the wakes), sp = the top of g_smp_stack's slice - here a 1 MiB host array, so the stack paint (from the slice's
 * base + 8 up to sp) writes only this test's memory and the host C code has room. The descriptor g_den_ctx is filled by address-of
 * expressions before the thread is created (main.c's order: before the release). The assembly has no exit: each scenario runs in a CHILD
 * PROCESS that does a fixed number of fields and then exits (N13: R0536's litmus form; no pthread_cancel); the parent compares.
 * The scenarios (each against the serial logged schedule's run of the same input, in another child):
 *   T-FA's inputs on the cores schedule with the real worker: run B (the 585-line step that wraps two fields), run S (a field that wraps
 *   once with lines closing after the wrap in the same step) and the parked loop, 12 fields each; and State of the Art, 300 fields (the
 *   Kickstart ROM and the diskette read in place) - each with the neutral body and with the forced-wait body (core 1 the slower side, so
 *   core 0's full-queue and wrap waits run): every F line (frame hash, audio, per-row hashes, samples, lines, step index), the row chain and
 *   the counts equal; the deadline disabled (no clock hook), as T-LIVE.
 *   The pin of SPEC 3.4 rule 8 on this executable's own disassembly (objdump): dw_loop is ldar; ldaxr; cmp (the ldaxr's register against
 *   the ldar's); b.hi dw_run; wfe; and the monitored address is &cores->P.pub (g_den_ctx.pub, asserted in every cores run).
 *   The S-field mutant: in a state where pub < replayed_serial (an S field of a K image: core 0's inline replays advance replayed_serial
 *   and pub is stale), the real b.hi loop calls the C function 0 times and sleeps (the wake counter advances: the host's event stream
 *   wakes wfe), while a copy of the file assembled with b.ne (smp_den_worker_bne, the only other change its global symbol's name) calls it
 *   millions of times and never sleeps - ADR-0081 D2.3's observation, made on the real loop.
 * On a host that is not aarch64 the test prints "SKIPPED: not an aarch64 host" and exits 0; R-HOST-ASM stays open for the board.
 */
#define _GNU_SOURCE
#include <stdio.h>
#define AM_CORES_SWITCH 1   /* R0542 Part B: am_pmu_rpi4.h's worker pair and its delta (the K body's stubs below); no layout depends on it */
#if !defined(__aarch64__)
int main(void) { puts("SKIPPED: not an aarch64 host - the real assembly worker runs on the board only (R-HOST-ASM)"); return 0; }
#else
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include "aminds/am_denise.h"
#include "smp_den_ctx.h"
#include "smp_layout.h"
#include "am_pmu_rpi4.h"
#include "smp_den_k.h"
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <unistd.h>
#include <sys/wait.h>

/* the host's stand-ins for what smp_entry.S and smp_rpi4.c provide on the board */
uint8_t g_smp_stack[64][16384] __attribute__((aligned(64)));   /* the slice the assembly paints: slice 0, 1 MiB to its top */
static uint64_t g_late[64];                                       /* the late area: [SMP_L_WAKES / 8] counts the wakes */
void smp_den_worker(void);
void smp_den_worker_bne(void);
void den_body_neutral(am_cores_t *c);
void den_body_fw(am_cores_t *c);
void den_body_k(am_cores_t *c);

/* R0542 Part B (N9): the K body runs with the PMU pair STUBBED by host functions of the same names - the bracket's ticks from the virtual
 * counter (EL0 may read it; the physical one traps on this host), cycles a fixed multiple, no events, the probe "ok". The real pair programs
 * core 1's PMU on the board only (R-PMU-CORE1). Core 1's thread is the only caller, so the bracket's start is a plain static. */
static uint64_t g_stub_t0;
static uint64_t stub_cnt(void) { uint64_t v; __asm__ volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(v) :: "memory"); return v; }
__attribute__((noinline)) void am_pmu_rpi4_worker_begin(void) { g_stub_t0 = stub_cnt(); }
__attribute__((noinline)) int am_pmu_rpi4_worker_read(am_pmu_worker_delta_t *d)
{
    unsigned i;
    d->ticks = stub_cnt() - g_stub_t0;
    d->cycles = d->ticks * 28u;
    for (i = 0; i < AM_PMU_WORKER_EVENTS; i++) d->ev[i] = 0u;
    d->pmceid0 = 0x7FFF0F3Fu;
    return 1;
}

enum { BODY_NEUTRAL = 0, BODY_FW = 1, BODY_K = 2, BODY_COUNT = 3 };
static int g_body;
static _Atomic uint64_t g_calls;
/* the symbol the assembly's one bl reaches: the wrapper body this scenario names */
void smp_den_worker_main(am_cores_t *c);
void smp_den_worker_main(am_cores_t *c)
{
    atomic_fetch_add_explicit(&g_calls, 1u, memory_order_relaxed);
    if (g_body == BODY_NEUTRAL) den_body_neutral(c);
    else if (g_body == BODY_FW) den_body_fw(c);
    else if (g_body == BODY_K) den_body_k(c);
    else (void)am_cores_worker_run(c);
}

static void pin(int cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s); (void)pthread_setaffinity_np(pthread_self(), sizeof s, &s); }
static int g_use_bne;
static void *worker_entry(void *arg)
{
    void *top = (uint8_t *)g_smp_stack + sizeof g_smp_stack;   /* the slice's top */
    (void)arg;
    pin(1);
    if (g_use_bne)
        __asm__ volatile("mov x22, xzr\n\tmov x26, %0\n\tmov sp, %1\n\tb smp_den_worker_bne" :: "r"(g_late), "r"(top) : "x22", "x26", "memory");
    else
        __asm__ volatile("mov x22, xzr\n\tmov x26, %0\n\tmov sp, %1\n\tb smp_den_worker" :: "r"(g_late), "r"(top) : "x22", "x26", "memory");
    __builtin_unreachable();
}
static int start_worker(void)
{
    pthread_t t; pthread_attr_t a;
    pthread_attr_init(&a);
    if (pthread_create(&t, &a, worker_entry, NULL) != 0) return 0;
    pthread_detach(t);
    return 1;
}

/* ---- one run in a child: the digest of every F line, the chain and the counts, written to fd ---- */
static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_disk_medium_t MED;
static hx_rec_t REC;
typedef struct { uint64_t digest, chain, n_line, n_sample, nfl, fqw, ww, wws, mw, calls, wakes, repl, k_replays, k_ee, k_hist, k_bticks; uint32_t k_probe, k_pm; int ok, k_seq_even; } result_t;
static int boot_input(int in)
{
    if (in == 0) rom_run_b(ROM); else if (in == 1) rom_run_s(ROM); else if (in == 2) rom_parked(ROM);
    if (in <= 2) return hx_boot(&M, ROM, sizeof ROM, NULL);
    return hx_load_rom() && hx_load_adf(0, &MED) && hx_boot(&M, hx_rom, hx_rom_len, &MED);
}
static uint64_t fields_of(int in) { return in <= 2 ? 12u : 300u; }
static void run_child(int in, int cores, int body, int fd)
{
    result_t r; size_t i; uint64_t steps = 0, repl0 = 0;
    memset(&r, 0, sizeof r);
    pin(0);
    hx_rec_init(&REC, 0);
    if (!boot_input(in) || !hx_attach(&M, &REC, &LOG)) goto out;
    if (cores) {
        am_cores_clock_t clk; memset(&clk, 0, sizeof clk);   /* no hook: the deadline disabled, as T-LIVE */
        g_body = body;
        g_den_ctx.pub = (uint64_t)(uintptr_t)&M.cores.P.pub;   /* main.c's fill: address-of only, before the release */
        g_den_ctx.repl = (uint64_t)(uintptr_t)&M.denise.replayed_serial;
        g_den_ctx.cores = (uint64_t)(uintptr_t)&M.cores;
        if (!start_worker()) goto out;
        if (am_machine_cores_start(&M, &clk) != AM_OK) goto out;
        if (g_den_ctx.pub != (uint64_t)(uintptr_t)&M.cores.P.pub) goto out;   /* the monitored address is the word core 0 stores */
        repl0 = atomic_load(&M.denise.replayed_serial);                       /* the replays before the start were core 0's, inline */
    }
    while (M.bus.fields_closed < fields_of(in) && steps < HX_STEP_CAP) {
        REC.step = steps;
        if (am_machine_step(&M) != AM_OK) goto out;
        hx_after_step(&REC);
        steps++;
    }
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
    r.calls = atomic_load(&g_calls); r.wakes = g_late[SMP_L_WAKES / 8];
    r.repl = atomic_load(&M.denise.replayed_serial) - repl0;                  /* the replays since the start: core 1's */
    if (cores && body == BODY_K) {   /* the K cell after the last run's publish (the worker publishes when its loop exits: wait for it, at most 1 s) */
        int w; unsigned b;
        struct timespec ms = { 0, 1000000 };
        for (w = 0; w < 1000; w++) {
            uint64_t s = atomic_load_explicit(&g_k_cell.seq, memory_order_acquire);
            if ((s & 1u) == 0u && atomic_load_explicit(&g_k_cell.replays, memory_order_relaxed) == r.repl) break;
            nanosleep(&ms, NULL);
        }
        r.k_seq_even = (atomic_load(&g_k_cell.seq) & 1u) == 0u;
        r.k_replays = atomic_load(&g_k_cell.replays); r.k_ee = atomic_load(&g_k_ee.ee); r.k_bticks = atomic_load(&g_k_cell.bticks);
        r.k_probe = atomic_load(&g_k_cell.probe); r.k_pm = atomic_load(&g_k_cell.pmceid0);
        for (b = 0; b < K_HIST_BINS; b++) r.k_hist += atomic_load(&g_k_cell.hist[b]);
    }
    r.ok = 1;
out:
    if (write(fd, &r, sizeof r) != (ssize_t)sizeof r) _exit(3);
    _exit(0);   /* the worker thread, asleep in wfe, ends with the process (N13) */
}
static result_t child(int in, int cores, int body)
{
    int p[2]; pid_t pid; result_t r; int st;
    memset(&r, 0, sizeof r);
    if (pipe(p) != 0) return r;
    fflush(stdout);
    pid = fork();
    if (pid == 0) { close(p[0]); run_child(in, cores, body, p[1]); }
    close(p[1]);
    if (read(p[0], &r, sizeof r) != (ssize_t)sizeof r) memset(&r, 0, sizeof r);
    close(p[0]);
    waitpid(pid, &st, 0);
    return r;
}

/* ---- the S-field state: pub < replayed_serial, nothing to replay ---- */
static am_cores_t SC;
static am_denise_t SD;
static void sfield_child(int bne, int fd)
{
    result_t r; struct timespec ts = { 0, 200000000 };
    memset(&r, 0, sizeof r);
    pin(0);
    atomic_store(&SD.replayed_serial, 10u); atomic_store(&SC.P.pub, 5u); SC.den = &SD; SC.pool_n = 1u;
    g_body = BODY_COUNT; g_use_bne = bne;
    g_den_ctx.pub = (uint64_t)(uintptr_t)&SC.P.pub; g_den_ctx.repl = (uint64_t)(uintptr_t)&SD.replayed_serial; g_den_ctx.cores = (uint64_t)(uintptr_t)&SC;
    if (!start_worker()) goto out;
    nanosleep(&ts, NULL);                                  /* 200 ms */
    r.calls = atomic_load(&g_calls); r.wakes = __atomic_load_n(&g_late[SMP_L_WAKES / 8], __ATOMIC_RELAXED); r.ok = 1;
out:
    if (write(fd, &r, sizeof r) != (ssize_t)sizeof r) _exit(3);
    _exit(0);
}
static result_t sfield(int bne)
{
    int p[2]; pid_t pid; result_t r; int st;
    memset(&r, 0, sizeof r);
    if (pipe(p) != 0) return r;
    fflush(stdout);
    pid = fork();
    if (pid == 0) { close(p[0]); sfield_child(bne, p[1]); }
    close(p[1]);
    if (read(p[0], &r, sizeof r) != (ssize_t)sizeof r) memset(&r, 0, sizeof r);
    close(p[0]);
    waitpid(pid, &st, 0);
    return r;
}

/* ---- rule 8's form on this executable's own disassembly ---- */
static int form_ok(char *why, size_t n)
{
    char exe[512], cmd[700]; ssize_t el = readlink("/proc/self/exe", exe, sizeof exe - 1u);
    FILE *p;
    char l[512]; int in = 0, k = 0, mine = 0; char mn[6][16] = { "" }, ar[6][64] = { "" };
    if (el <= 0) { snprintf(why, n, "cannot read /proc/self/exe"); return 0; }
    exe[el] = 0;
    snprintf(cmd, sizeof cmd, "objdump -d --no-show-raw-insn '%s' 2>/dev/null", exe);   /* this process's own image, not the shell's */
    p = popen(cmd, "r");
    if (!p) { snprintf(why, n, "no objdump"); return 0; }
    while (fgets(l, sizeof l, p)) {
        if (strstr(l, "<smp_den_worker>:")) { mine = 1; continue; }        /* the real file's loop, not the b.ne copy's */
        if (strstr(l, "<smp_den_worker_bne>:")) { mine = 0; continue; }
        if (mine && strstr(l, "<dw_loop>:")) { in = 1; k = 0; continue; }
        if (in && k < 5) {
            char a[64] = "", m[16] = "";
            if (sscanf(l, " %*[0-9a-f]: %15s %63[^\n]", m, a) >= 1) { snprintf(mn[k], 16, "%s", m); snprintf(ar[k], 64, "%s", a); k++; }
            if (k == 5) break;
        }
    }
    pclose(p);
    {
        char xa[8] = "", xr[8] = "", xb[8] = "", xp[8] = "", c1[8] = "", c2[8] = "";
        int ok = k == 5 && !strcmp(mn[0], "ldar") && !strcmp(mn[1], "ldaxr") && !strcmp(mn[2], "cmp") && !strcmp(mn[3], "b.hi") && !strcmp(mn[4], "wfe")
              && sscanf(ar[0], "%7[^,], [%7[^]]", xa, xr) == 2 && sscanf(ar[1], "%7[^,], [%7[^]]", xb, xp) == 2 && sscanf(ar[2], "%7[^,], %7s", c1, c2) == 2
              && !strcmp(c1, xb) && !strcmp(c2, xa) && strstr(ar[3], "<dw_run>") != NULL;
        snprintf(why, n, "dw_loop: %s %s; %s %s; %s %s; %s %s; %s", mn[0], ar[0], mn[1], ar[1], mn[2], ar[2], mn[3], ar[3], mn[4]);
        return ok;
    }
}

int main(void)
{
    static const char *const nm[] = { "run B", "run S", "the parked loop", "State of the Art (300 fields)" };
    char why[512]; int in, body; uint64_t frq;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(frq));
    printf("=== R0542 test_den_worker_asm: the real smp_den_worker.S on an aarch64 host (ADR-0081 D2; SPEC 2.3; R-HOST-ASM); counter %llu Hz ===\n", (unsigned long long)frq);
    if (sysconf(_SC_NPROCESSORS_ONLN) < 2) { puts("INVALID: fewer than two CPUs"); return 2; }
    HX_CHECK(form_ok(why, sizeof why), "rule 8's form on the linked object: %s", why);
    for (in = 0; in < 4; in++) {
        result_t ser = child(in, 0, 0);
        HX_CHECK(ser.ok, "%s: the serial logged schedule (%llu F lines)", nm[in], (unsigned long long)ser.nfl);
        for (body = BODY_NEUTRAL; body <= BODY_K; body++) {
            result_t cor = child(in, 1, body);
            HX_CHECK(cor.ok && ser.ok && cor.digest == ser.digest && cor.chain == ser.chain && cor.n_line == ser.n_line && cor.n_sample == ser.n_sample && cor.nfl == ser.nfl,
                     "%s, the cores schedule with the real assembly worker and the %s body: every F line, the row chain and the counts equal the serial run's (%llu F lines; fqw %llu ww %llu wws %llu mw %llu; the C function called %llu times, %llu wakes)",
                     nm[in], body == BODY_FW ? "forced-wait" : (body == BODY_K ? "K (pair stubbed)" : "neutral"), (unsigned long long)cor.nfl, (unsigned long long)cor.fqw, (unsigned long long)cor.ww,
                     (unsigned long long)cor.wws, (unsigned long long)cor.mw, (unsigned long long)cor.calls, (unsigned long long)cor.wakes);
            if (body == BODY_K)
                HX_CHECK(cor.ok && cor.k_seq_even && cor.k_replays == cor.repl && cor.k_hist == cor.repl && cor.k_ee == 0u && cor.k_probe == K_PROBE_OK && cor.k_pm == 0x7FFF0F3Fu,
                         "%s, the K body: the K cell after the last publish - seq even, replays %llu = the replays since the start %llu (replayed_serial's advance), histogram total %llu, ee %llu (0: no empty entry with b.hi), probe ok, PMCEID0 handed over; busy ticks %llu",
                         nm[in], (unsigned long long)cor.k_replays, (unsigned long long)cor.repl, (unsigned long long)cor.k_hist, (unsigned long long)cor.k_ee,
                         (unsigned long long)cor.k_bticks);
        }
    }
    {
        result_t hi = sfield(0), ne = sfield(1);
        HX_CHECK(hi.ok && hi.calls == 0u && hi.wakes > 0u, "the S-field state (pub 5 < replayed_serial 10) for 200 ms, the real b.hi loop: the C function called %llu times (want 0), %llu wakes from wfe (it sleeps)",
                 (unsigned long long)hi.calls, (unsigned long long)hi.wakes);
        HX_CHECK(ne.ok && ne.calls > 100000u && ne.wakes == 0u, "the same state, the b.ne copy (ADR-0080 D12.1 as first worded): the C function called %llu times, %llu wakes - it never sleeps (ADR-0081 D2.3)",
                 (unsigned long long)ne.calls, (unsigned long long)ne.wakes);
    }
    return hx_finish("test_den_worker_asm");
}
#endif
