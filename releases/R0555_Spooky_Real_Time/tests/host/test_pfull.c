/*
 * test_pfull.c - R0555 T-PFULL (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D4.7, D10.5, D11, RATIFIED by Francesco 2026-11-09,
 * "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). Linked with aminds_machine_cores_check (P1 and P2 at every wait; am_bus_deliver_rows'
 * re-entry asserted, M12) and the pthread worker of tools/refexport/rx_cores.c (the delay generator).
 *
 * R-EXP-INLINE's construct driven: run B (a 585-line step) and run F (a 1,170-line step: more than the 1,024-row ring, and about 4,150
 * samples, more than the 4,096-sample ring), both sinks, the step driver; serial against cores with the Oracle delays (seed 1) and the
 * LIVE delays (seed 3) and with a held worker (LOCKSTEP); and run F with the audio sink only, so that the sample ring alone fills. Each sink's stream equal to the serial run's (D4.7: the partitions are not compared); run F drains inline on
 * cores; den_record_overflow 0; no step fails.
 */
#define HX_WITH_RX 1
#include "r0555_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR;

/* recipe 0 run B, 1 run F, 2 run F with the audio sink only (no row: the sample ring alone fills, about 4,150 > 4,096) */
static int run(hx_rec_t *r, int recipe, int mode, uint64_t seed, uint64_t *inl, uint32_t *rpk, uint32_t *spk, uint64_t *maxl)
{
    rx_cores_cfg_t cfg; r5_drive_t d; int ok;
    if (recipe == 0) rom_run_b(ROM); else rom_run_f(ROM);
    hx_rec_init(r, 1); memset(&d, 0, sizeof d);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (recipe == 2 && am_machine_detach_display_sink(&M) != AM_OK) return 0;
    if (mode >= 0) { hx_cfg(&cfg, mode, seed); if (!hx_cores_begin(&M, &cfg)) return 0; }
    ok = r5_run_steps(&M, r, recipe == 0 ? 10u : 8u, &d, NULL, NULL);
    *inl = LOG.inline_drains; *rpk = LOG.row_peak; *spk = LOG.smp_peak; *maxl = d.max_lines;
    ok = (mode >= 0 ? hx_cores_end(&M) : hx_detach(&M)) && ok;
    return ok && M.chipset.den_record_overflow == 0u;
}

int main(void)
{
    static const char *rn[3] = { "run B (585 lines in one step)", "run F (1,170 lines in one step)", "run F, the audio sink only" };
    /* the held worker (LOCKSTEP: a replay only on a grant from core 0's waits) keeps Denise 255 records behind, so the inline drain meets
     * marks whose closes are unreplayed - the case M13 removes */
    static const int modes[3] = { RX_DELAY_ORACLE, RX_DELAY_LIVE, RX_DELAY_LOCKSTEP };
    static const uint64_t seeds[3] = { 1u, 3u, 0u };
    static const char *mn[3] = { "Oracle", "LIVE", "held-worker" };
    int rcp, mi;
    printf("=== R0555 T-PFULL: steps beyond the log's rings, cores against serial (library: %s) ===\n", R0555_LIB_FLAGS);
    for (rcp = 0; rcp < 3; rcp++) {
        uint64_t inl0, inl, ml0, ml; uint32_t rp0, sp0, rp, sp;
        HX_CHECK(run(&SER, rcp, -1, 0u, &inl0, &rp0, &sp0, &ml0), "%s: serial, longest step %llu lines, inline drains %llu, peaks %u rows / %u samples",
                 rn[rcp], (unsigned long long)ml0, (unsigned long long)inl0, rp0, sp0);
        for (mi = 0; mi < 3; mi++) {
            int ok = run(&COR, rcp, modes[mi], seeds[mi], &inl, &rp, &sp, &ml);
            HX_CHECK(ok, "%s: cores (%s delays, seed %llu): every step AM_OK, den_record_overflow 0; inline drains %llu, peaks %u rows / %u samples",
                     rn[rcp], mn[mi], (unsigned long long)seeds[mi], (unsigned long long)inl, rp, sp);
            HX_CHECK(ok && r5_sink_streams_equal(&SER, &COR, SER.nev, COR.nev), "%s: each sink's stream (rows with their markers; samples) equal to the serial run's (%zu and %zu events; rows %llu/%llu, samples %llu/%llu, frames %llu/%llu)",
                     rn[rcp], SER.nev, COR.nev, (unsigned long long)SER.n_line, (unsigned long long)COR.n_line, (unsigned long long)SER.n_sample,
                     (unsigned long long)COR.n_sample, (unsigned long long)SER.n_frame, (unsigned long long)COR.n_frame);
            /* [test-authoring fix, Gate 3: under load Denise lags inside the step, the samples' ring may fill first and the rows' peak stay below
             * 1,024 - the construct is a FULL RING, either one; was "the row peak at the ring's 1,024", which failed under ctest -j2] */
            if (rcp == 1) HX_CHECK(ok && inl > 0u && (rp == AM_PRES_ROWS || sp == AM_PRES_SAMPLES), "%s: the construct is reached on cores: %llu inline drains, a ring full (rows %u of %u, samples %u of %u)", rn[rcp],
                                   (unsigned long long)inl, rp, (unsigned)AM_PRES_ROWS, sp, (unsigned)AM_PRES_SAMPLES);
            if (rcp == 2) HX_CHECK(ok && inl > 0u && sp == AM_PRES_SAMPLES && rp == 0u, "%s: the sample ring fills on cores: %llu inline drains, the sample peak at the ring's %u, no row",
                                   rn[rcp], (unsigned long long)inl, (unsigned)AM_PRES_SAMPLES);
        }
    }
    return hx_finish("T-PFULL");
}
