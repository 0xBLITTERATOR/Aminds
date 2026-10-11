/*
 * test_cores_fa.c - R0541 T-FA, the field's end (F-A): written first, run first (specs/denise_core1_host.md 3.1; ADR-0080 D7, RATIFIED
 * by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."). docs/prototype/fa_unit.c and docs/gate2_attempt1_evidence/fa_g2.c
 * are its prototypes.
 *
 * THIS IS THE FORM OF GATE 3 COMMIT 2 ("today"): it documents F-A on the code as it stands before the mechanism lands. A driver that
 * replays late - the test-only deferred schedule with a 1,024-record pool and the log attached by hand (bypassing R-PRES-DEFER's refusal
 * on purpose), and at the end of every step am_bus_den_wait(den_serial - 1) then am_bus_present - delivers the same rows (the same row
 * chain) but calls on_frame fewer times than the serial logged schedule: the log's end-of-field marker is read from the timing at the
 * append, and the field's last row is appended after the wrap clock. Recorded on the base (docs/prototype/p_fa.out): run B 12 against 3,
 * the parked loop 12 against 2, 3,744 rows and the row chain e010e31a398619ac on all four. The commit that lands D7 INVERTS it.
 */
#include "cores_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_den_record_t POOL[1024];
static hx_rec_t SER, LATE;

static int run(hx_rec_t *r, int late, int rom_kind)
{
    if (rom_kind == 0) rom_run_b(ROM); else rom_parked(ROM);
    hx_rec_init(r, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL)) return 0;
    if (!late) {
        if (!hx_attach(&M, r, &LOG)) return 0;
    } else {
        if (!hx_attach(&M, r, NULL)) return 0;
        if (am_bus_den_defer(&M.bus, POOL, 1024u) != AM_OK) { puts("  setup: am_bus_den_defer refused"); return 0; }
        memset(&LOG, 0, sizeof LOG); M.bus.pres = &LOG;   /* white-box: R-PRES-DEFER's refusal bypassed on purpose (SPEC 3.1) */
    }
    if (hx_run_fields(&M, r, 12u, late) == 0u) return 0;
    if (late) { am_bus_den_wait(&M.bus, M.bus.den_serial - 1u); am_bus_present(&M.bus); hx_after_step(r); }
    return 1;
}

int main(void)
{
    static const char *names[2] = { "run B", "parked" };
    int k;
    printf("=== R0541 T-FA: the field's end (F-A), form of Gate 3 commit 2 (today's code) ===\n");
    for (k = 0; k < 2; k++) {
        int ok = run(&SER, 0, k) && run(&LATE, 1, k);
        HX_CHECK(ok, "%s: the serial logged and the late-replay drivers ran 12 fields", names[k]);
        if (!ok) continue;
        printf("    %s serial: rows=%llu on_frame=%llu chain=%016llx F-lines=%zu total=%016llx | late: rows=%llu on_frame=%llu chain=%016llx F-lines=%zu total=%016llx\n",
               names[k], (unsigned long long)SER.n_line, (unsigned long long)SER.n_frame, (unsigned long long)SER.chain, SER.nfl, (unsigned long long)SER.g2_total,
               (unsigned long long)LATE.n_line, (unsigned long long)LATE.n_frame, (unsigned long long)LATE.chain, LATE.nfl, (unsigned long long)LATE.g2_total);
        HX_CHECK(SER.n_line == 3744u && SER.chain == 0xe010e31a398619acull && SER.n_frame == 12u,
                 "%s: the serial logged schedule delivers 3,744 rows, row chain e010e31a398619ac, 12 on_frame (p_fa.out)", names[k]);
        HX_CHECK(LATE.n_line == SER.n_line && LATE.chain == SER.chain, "%s: the late-replay driver delivers the same rows (the same row chain)", names[k]);
        HX_CHECK(LATE.n_frame < SER.n_frame, "%s: F-A on today's code - the late-replay driver calls on_frame %llu times, fewer than the serial schedule's %llu",
                 names[k], (unsigned long long)LATE.n_frame, (unsigned long long)SER.n_frame);
        if (k == 0) {
            HX_CHECK(SER.nfl == 11u && SER.fl[5].lines == 789u && SER.fl[5].frame_hash == 0x865059faef2340a2ull && SER.fl[6].lines == 147u &&
                     SER.g2_total == 0x743b9096bde2dc90ull,
                     "run B serial: 11 F lines (12 fields, the 585-line step wraps two), F 5 = 789 lines 865059faef2340a2, F 6 = 147, total 743b9096bde2dc90 (p_fa_rev2.out)");
        } else {
            HX_CHECK(SER.nfl == 12u && SER.g2_total == 0x6453e91863bc4aedull, "parked serial: 12 F lines, total 6453e91863bc4aed (p_fa_rev2.out)");
        }
    }
    return hx_finish("T-FA");
}
