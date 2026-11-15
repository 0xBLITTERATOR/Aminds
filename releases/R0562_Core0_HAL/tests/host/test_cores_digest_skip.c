/*
 * test_cores_digest_skip.c - R0562 proposal A, Gate 3 (ADR-0066 Amendment A2 [the draft's letter], RATIFIED by Francesco 2026-11-16, "R0562 A: ratifico";
 * adr_0066_a2_digest_draft.md revision 3, Decision 4 and the "Mutants" list, number 3). Written BEFORE the code.
 *
 * The cores schedule with NO line attached - the shipped image's shape: the digests are absent, and the order ADR-0080 D4 needs (the record is closed
 * before pub reaches it) is carried by `closed` alone. Built against aminds_machine_cores_check (AM_CORES AM_CORES_CHECK): the D4.3 check at the hand-over
 * (am_bus.c: `!rec->closed || pub >= rec->serial`) fires on every record that is published early, and the worker's own assert (am_cores.c) on a slot that is
 * not closed. ADR-0080's mutant 14 ("pub stored before the digests", releases/R0541_Denise_Core1/tests/host/mutate_cores.sh) applied to the changed code must
 * fail this test: that is the kill shown on the changed code (the mutant's patch text restated for bus_rec_close(bus, rec), see mutate_r0562a.sh).
 *   C1 run B, 12 fields, serial schedule: the reference
 *   C2 the cores schedule, every delay 0, no line: the F lines, rows and samples equal the reference's; every closed record of the pool holds digest = 0, pa_digest = 0
 *   C3 seeded delays 1..4 on run B, no line: equal
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include "aminds/am_bus.h"
#include <pthread.h>
#include <sched.h>

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t REF, COR;

static int run(hx_rec_t *r, int cores, int mode, uint64_t seed, unsigned *closed, unsigned *with_digest)
{
    rx_cores_cfg_t cfg; uint64_t steps = 0; int ok = 1;
    hx_rec_init(r, 0);
    rom_run_b(ROM);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;     /* hx_attach never attaches a line */
    if (cores) { hx_cfg(&cfg, mode, seed); if (!hx_cores_begin(&M, &cfg)) return 0; }
    while (M.bus.fields_closed < 12u && steps < HX_STEP_CAP) {
        r->step = steps;
        if (am_machine_step(&M) != AM_OK) { ok = 0; break; }
        hx_after_step(r);
        steps++;
    }
    if (M.bus.fields_closed < 12u) ok = 0;
    if (cores) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    if (closed) {
        unsigned i; *closed = 0; *with_digest = 0;
        for (i = 0; i < M.bus.den_n; i++) {
            const am_den_record_t *rec = &M.bus.den_recs[i];
            if (rec->closed) { (*closed)++; if (rec->digest != 0u || rec->pa_digest != 0u) (*with_digest)++; }
        }
    }
    return ok;
}
static int same(const hx_rec_t *a, const hx_rec_t *b) { return hx_fl_prefix(a, b) < 0 && a->chain == b->chain && a->n_line == b->n_line && a->n_sample == b->n_sample; }

int main(void)
{
    unsigned closed = 0, wd = 0; uint64_t seed;
    printf("=== R0562 A T-CORES-NOLINE: the cores schedule with no line, the check library (%s) ===\n", R0541_LIB_FLAGS);
    HX_CHECK(run(&REF, 0, 0, 0, NULL, NULL), "C1: the serial reference of run B, 12 fields, no line");
    HX_CHECK(run(&COR, 1, RX_DELAY_NONE, 0, &closed, &wd) && same(&REF, &COR) && M.bus.den_retain == 0u,
             "C2: the cores schedule, every delay 0, no line (den_retain = 0): output equal to the serial reference's");
    HX_CHECK(closed > 0u && wd == 0u, "C2: the pool holds %u closed record(s), %u of them with a digest: with no line none is digested", closed, wd);
    for (seed = 1; seed <= 4u; seed++)
        HX_CHECK(run(&COR, 1, RX_DELAY_LIVE, seed, NULL, NULL) && same(&REF, &COR), "C3: seeded delays (seed %llu), no line: output equal", (unsigned long long)seed);
    return hx_finish("T-CORES-NOLINE");
}
