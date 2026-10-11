/*
 * test_cores_queue_check.c - R0541 T-QUEUE (d) and (e) (specs/denise_core1_host.md 3.3; ADR-0080 D6.4, D9, RATIFIED by Francesco
 * 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutant 10). Linked with aminds_machine_cores_check (AM_CORES_CHECK: P1 and P2 are
 * asserted inside src/machine's waits, and the reset's open asserts the drain's postcondition; a violation aborts) and with
 * tools/refexport/rx_cores.c, the host cores schedule, its worker HELD (RX_DELAY_LOCKSTEP): it replays a record only on a grant, and
 * core 0 grants one at each poll of a wait in progress - the worker is the slower side by construction, so every wait waits.
 *   (d) P1 holds at every wait entry and poll: run B (the 585-line step: hundreds of forced full-queue waits, merge waits) runs to its
 *       end under the checks, and its rows and samples equal the serial schedule's (the F lines are T-FA's and T-SINKS', with D7).
 *   (e) the second caller of bus_den_open: machine resets between steps of a held-worker run; the reset's drain waits, then the open at the
 *       reset's end finds every closed record replayed (asserted in the check build). Without the drain (mutant 10) the assert aborts.
 */
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include "rx_cores.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR;

static int cores_run(hx_rec_t *r, int resets)
{
    rx_cores_cfg_t cfg;
    uint64_t steps = 0, fc0; int rs = 0, st;
    rom_run_b(ROM);
    hx_rec_init(r, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    rx_cores_cfg_default(&cfg);
    cfg.delay_mode = RX_DELAY_LOCKSTEP; cfg.deadline = RX_DEADLINE_NONE; cfg.watchdog_s = 60u;
    st = rx_cores_start(&M, &cfg, stdout);
    if (st == 2) { puts("INVALID: fewer than two CPUs"); exit(2); }
    if (st != 0) return 0;
    while (M.bus.fields_closed < 12u && steps < 40000000ull) {
        am_status_t s;
        r->step = steps;
        fc0 = M.bus.fields_closed;
        s = am_machine_step(&M);
        if (s != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)s); rx_cores_stop(stdout); return 0; }
        hx_after_step(r);
        if (resets && rs < resets && M.bus.fields_closed == (uint64_t)(2 * rs + 2) && M.bus.fields_closed != fc0) {
            if (am_machine_reset(&M) != AM_OK) { puts("  am_machine_reset failed"); rx_cores_stop(stdout); return 0; }
            rs++;
        }
        steps++;
    }
    printf("    cores run: %llu steps, fqw %llu, mw %llu, ww %llu, reset drains %llu (waited %llu), resets %d\n", (unsigned long long)steps,
           (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.mw, (unsigned long long)M.bus.ww,
           (unsigned long long)M.bus.wait_n[AM_CORES_W_DRAIN_RESET], (unsigned long long)M.bus.wait_spun[AM_CORES_W_DRAIN_RESET], rs);
    if (!hx_detach(&M)) { puts("  the detach (the drain-sink) failed"); rx_cores_stop(stdout); return 0; }
    if (am_machine_cores_stop(&M) != AM_OK) { puts("  am_machine_cores_stop failed"); rx_cores_stop(stdout); return 0; }
    rx_cores_stop(stdout);
    return resets ? rs == resets : 1;
}
static int serial_run(hx_rec_t *r, int resets)
{
    uint64_t steps = 0, fc0; int rs = 0;
    rom_run_b(ROM);
    hx_rec_init(r, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    while (M.bus.fields_closed < 12u && steps < 40000000ull) {
        r->step = steps;
        fc0 = M.bus.fields_closed;
        if (am_machine_step(&M) != AM_OK) return 0;
        hx_after_step(r);
        if (resets && rs < resets && M.bus.fields_closed == (uint64_t)(2 * rs + 2) && M.bus.fields_closed != fc0) {
            if (am_machine_reset(&M) != AM_OK) return 0;
            rs++;
        }
        steps++;
    }
    return hx_detach(&M);
}

int main(void)
{
    printf("=== R0541 T-QUEUE (d)(e): P1 at every wait, the reset's open (library: %s) ===\n", R0541_LIB_FLAGS);
    HX_CHECK(serial_run(&SER, 0) && cores_run(&COR, 0), "(d) run B on the cores schedule with a held worker completed under the predicate checks (P1, P2 at every wait entry and poll)");
    HX_CHECK(COR.n_line == SER.n_line && COR.chain == SER.chain && COR.n_sample == SER.n_sample,
             "(d) the rows (%llu, row chain %016llx) and the samples (%llu) equal the serial schedule's", (unsigned long long)COR.n_line, (unsigned long long)COR.chain, (unsigned long long)COR.n_sample);
    HX_CHECK(M.bus.fqw >= 330u, "(d) the held worker forced %llu full-queue waits", (unsigned long long)M.bus.fqw);
    HX_CHECK(serial_run(&SER, 3) && cores_run(&COR, 3), "(e) three machine resets at field boundaries of a held-worker run: each reset's drain ran and the open at its end did not refuse (the check build asserts every closed record replayed there)");
    HX_CHECK(COR.n_line == SER.n_line && COR.chain == SER.chain && COR.n_sample == SER.n_sample,
             "(e) with the resets, the rows (%llu, chain %016llx) and samples equal the serial schedule's", (unsigned long long)COR.n_line, (unsigned long long)COR.chain);
    HX_CHECK(M.bus.wait_spun[AM_CORES_W_DRAIN_RESET] == 3u, "(e) each of the three reset drains had to wait for the held worker (%llu)", (unsigned long long)M.bus.wait_spun[AM_CORES_W_DRAIN_RESET]);
    return hx_finish("T-QUEUE-check");
}
