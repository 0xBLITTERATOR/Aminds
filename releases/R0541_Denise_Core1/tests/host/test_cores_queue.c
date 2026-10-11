/*
 * test_cores_queue.c - R0541 T-QUEUE (a), (b), (c), (f): the pool, the ring and the full-queue wait's position (specs/denise_core1_host.md
 * 3.3; ADR-0080 D4, D6, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutants 3, 4, 15). Linked with
 * aminds_machine_cores. (d) P1 and (e) the second caller of bus_den_open need the test-only checks: test_cores_queue_check.c.
 *
 * SINGLE-THREADED, with a SCRIPTED WORKER: the cores schedule is started with a clock hook that the test owns; core 0 calls it only from
 * inside a wait (at the wait's entry and every 64 spins), and the hook replays records there - none, one (the record the wait awaits),
 * or all published - so no thread timing is involved and the worker is "never run" except where the test chooses. The hook also takes the
 * snapshots: the state at each full-queue wait's entry and the ring's occupancy after each scripted replay.
 */
#include "cores_harness.h"
#include "aminds/am_cores.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t R;

enum { POL_ONE = 1, POL_ALL = 2 };
static struct {
    int policy;
    uint64_t calls, ticks;
    uint64_t first_s, first_r, first_awaited; int first_seen;   /* the first full-queue wait's entry */
    int den_hpos_bad; uint64_t fq_entries;                       /* (c): the chipset's last tick at the wait's entry */
    uint32_t occ_max;                                            /* (b): the ring's occupancy after a scripted replay */
} SC;

static void scripted_replay_one(void)
{
    am_denise_t *den = &M.denise;
    uint64_t r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);
    uint64_t p = atomic_load_explicit(&M.cores.P.pub, memory_order_acquire);
    const am_den_record_t *rec;
    if (r >= p) return;
    rec = &M.cores.pool[r % M.cores.pool_n];
    if (rec->reset_only) am_denise_process_reset_only(den, rec); else (void)am_denise_replay(den, rec);
}
static uint64_t scripted_now(void *ctx)
{
    am_denise_t *den = &M.denise;
    uint64_t r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);
    uint32_t occ;
    (void)ctx;
    SC.calls++;
    if (M.bus.wait_active == AM_CORES_W_FQ) {
        /* a full-queue wait: the scripted worker satisfies every wait at its first call, which is the wait's entry */
        if (!SC.first_seen) {
            SC.first_seen = 1; SC.first_s = M.bus.den_serial; SC.first_r = r; SC.first_awaited = M.bus.den_serial + 1u - AM_DEN_POOL;
        }
        if (M.chipset.den_hpos != 226u) SC.den_hpos_bad++;
        SC.fq_entries++;
    }
    if (M.bus.wait_active != AM_CORES_W_NONE) {   /* a poll of a wait still in progress (the closing read after the wait replays nothing) */
        if (SC.policy == POL_ALL) (void)am_cores_worker_run(&M.cores);
        else if (SC.policy == POL_ONE) scripted_replay_one();
    }
    occ = atomic_load_explicit(&den->ring_w, memory_order_acquire) - atomic_load_explicit(&den->ring_r, memory_order_relaxed);
    if (occ > SC.occ_max) SC.occ_max = occ;
    return ++SC.ticks;
}

static int start_cores(void (*rom_fn)(unsigned char *), int policy)
{
    am_cores_clock_t clk;
    rom_fn(ROM);
    hx_rec_init(&R, 0);
    memset(&SC, 0, sizeof SC); SC.policy = policy;
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, &R, &LOG)) return 0;
    /* the test's worker satisfies every wait at its first poll, so a wait that needs 10,000,000 polls is a wait it cannot satisfy: it
     * stalls and the step fails (a defect, mutant 3, ends in a failure rather than a hang) */
    memset(&clk, 0, sizeof clk); clk.now = scripted_now; clk.delta = 10000000u; clk.delta_lock = 10000000u;
    if (am_machine_cores_start(&M, &clk) != AM_OK) { puts("  am_machine_cores_start refused"); return 0; }
    return 1;
}
/* steps until a step closes at least `lines` lines (or `fields` fields closed); returns the lines of the longest step and its fqw delta */
static int run_until_long_step(uint64_t fields, uint64_t *maxlines, uint64_t *fq_in_max)
{
    uint64_t steps = 0;
    *maxlines = 0; *fq_in_max = 0;
    while (M.bus.fields_closed < fields && steps < 40000000ull) {
        uint64_t s0 = M.bus.den_serial, f0 = M.bus.fqw;
        am_status_t st;
        R.step = steps;
        st = am_machine_step(&M);
        if (st != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)st); return 0; }
        hx_after_step(&R);
        if (M.bus.den_serial - s0 > *maxlines) { *maxlines = M.bus.den_serial - s0; *fq_in_max = M.bus.fqw - f0; }
        steps++;
    }
    return 1;
}

int main(void)
{
    uint64_t ml, fq;
    int ok;
    printf("=== R0541 T-QUEUE (a)(b)(c)(f): the pool, the ring, the full-queue wait's position (library: %s) ===\n", R0541_LIB_FLAGS);

    /* (a) slot return, (c) position, and (f) on run B: the worker never run but by a wait, one record per wait (POL_ONE). The merge wait at
     * every step's end replays up to S+k-2, so the queue fills only inside a step that closes more than N lines: run B's 585-line step */
    ok = start_cores(rom_run_b, POL_ONE) && run_until_long_step(12u, &ml, &fq);
    HX_CHECK(ok && SC.first_seen, "(a) the cores schedule ran run B's 12 fields with a worker that replays only inside a wait");
    if (ok && SC.first_seen) {
        printf("    first full-queue wait: den_serial s = %llu (the record just closed), replayed_serial r = %llu, awaited = s + 1 - N = %llu\n",
               (unsigned long long)SC.first_s, (unsigned long long)SC.first_r, (unsigned long long)SC.first_awaited);
        HX_CHECK(SC.first_s - SC.first_r == AM_DEN_POOL && SC.first_awaited == SC.first_r + 1u,
                 "(a) slot return: the open of record s + 1 waits only when the %u slots hold %u closed unreplayed records (s - r = N), and it awaits replayed_serial >= s + 1 - N = r + 1",
                 AM_DEN_POOL, AM_DEN_POOL);
        HX_CHECK(M.bus.fqw > 0u && M.bus.fqw == SC.fq_entries, "(a) every full-queue wait counted (fqw %llu, entries seen %llu)", (unsigned long long)M.bus.fqw, (unsigned long long)SC.fq_entries);
        HX_CHECK(SC.den_hpos_bad == 0u, "(c) position: at every full-queue wait's entry the chipset has not ticked this clock yet (den_hpos is the previous clock's 226 in %llu of %llu)",
                 (unsigned long long)(SC.fq_entries - SC.den_hpos_bad), (unsigned long long)SC.fq_entries);
        HX_CHECK(atomic_load(&M.denise.ring_overflow) == 0u, "(a) no latch");
    }
    HX_CHECK(ok && ml == 585u, "(f) run B: its longest step closes %llu lines (585 expected: R0522's frozen step, p_step.out)", (unsigned long long)ml);
    HX_CHECK(ok && fq >= 330u, "(f) run B: %llu full-queue waits in the 585-line step (at least 330)", (unsigned long long)fq);
    (void)am_machine_cores_stop(&M);

    /* (f) forced waits on run F's 1,170-line step, the worker never run but one record per wait */
    ok = start_cores(rom_run_f, POL_ONE) && run_until_long_step(6u, &ml, &fq);
    HX_CHECK(ok && ml >= 1155u, "(f) run F: its longest step closes %llu lines (at least 1,155 asserted before counting; 1,170 in p_step.out)", (unsigned long long)ml);
    HX_CHECK(ok && fq >= 900u, "(f) run F: %llu full-queue waits in that step (at least 900)", (unsigned long long)fq);
    (void)am_machine_cores_stop(&M);

    /* (b) the ring bound at the limits: the worker run only when the pool is full, replaying everything published (POL_ALL) */
    ok = start_cores(rom_run_f, POL_ALL) && run_until_long_step(6u, &ml, &fq);
    HX_CHECK(ok && ml >= 1155u && M.bus.fqw >= 4u, "(b) run F with the worker run only at full-queue waits, all records each time: %llu lines in its longest step, %llu waits",
             (unsigned long long)ml, (unsigned long long)M.bus.fqw);
    HX_CHECK(ok && SC.occ_max == AM_DEN_POOL, "(b) the most rows produced and undelivered is N = %u (measured %u), inside the ring of %u (the bound of D4.6: at most N - 1 before a production)",
             AM_DEN_POOL, (unsigned)SC.occ_max, AM_DEN_RING);
    HX_CHECK(ok && atomic_load(&M.denise.ring_overflow) == 0u, "(b) ring_overflow stays 0 with the pool and the ring at their limits");
    (void)am_machine_cores_stop(&M);
    return hx_finish("T-QUEUE");
}
