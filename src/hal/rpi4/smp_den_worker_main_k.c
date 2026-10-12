/*
 * smp_den_worker_main_k.c - R0542 (ADR-0081 D3.1, D5, D9, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
 * A-Q3 c."; ADR-0080 D15.1 as amended; SPEC 6.1): THE K WRAPPER, the one C function core 1's assembly loop calls (smp_den_worker.S dw_run)
 * in the tripwire image (sitting (c)). It loops am_cores_worker_step and brackets EACH call with the PMU pair of am_pmu_rpi4.c (D1: a
 * replay is one step call, so the bracket is one replay - never a run of up to 229, G0 F-A):
 *
 *   begin (programs core 1's PMU and runs the probe on its first call; opens the bracket) -> step -> read (closes it, the deltas)
 *
 * and accumulates each delta into core 1's private accumulators OUTSIDE the bracket, so the instrument's own stores are never counted in a
 * later bracket. A step call that finds nothing to replay ends the run; if it was the run's FIRST call, the entry was empty (ee, D9.5: 0
 * with b.hi in a correct image, millions with b.ne). When the loop exits after at least one replay the K cell is published once, under its
 * sequence word (D9.2, D9.4). The empty first `begin` of the terminating call is the instrument's cost, counted nowhere.
 *
 * W4's include set plus smp_den_k.h and the pair's am_pmu_rpi4.h (W9 rule 9); it names no PMU register (it calls the pair); every function
 * it reaches other than the machine's and the pair is static inline always_inline in smp_den_k.h. It defines the three K objects once
 * (core 1 is their writer).
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
#include "am_pmu_rpi4.h"
#include "smp_den_k.h"

k_cell_t g_k_cell;
k_ee_t   g_k_ee;
k_priv_t g_k_priv;

void smp_den_worker_main(am_cores_t *c)
{
    unsigned n = 0u;

    for (;;) {
        am_pmu_worker_delta_t d;
        int ok;

        am_pmu_rpi4_worker_begin();                       /* programs core 1's PMU on its first call; opens a bracket */
        if (am_cores_worker_step(c) == 0u) {
            if (n == 0u) {
                k_ee_inc();
            }
            break;
        }
        ok = am_pmu_rpi4_worker_read(&d);                 /* closes the bracket: the deltas of one replay */
        k_accumulate(ok, d.ticks, d.cycles, d.ev, d.pmceid0);   /* outside the bracket; core 1's private lines */
        n++;
    }
    if (n != 0u) {
        k_publish();                                      /* the K cell, once per run, under the sequence word */
    }
}
