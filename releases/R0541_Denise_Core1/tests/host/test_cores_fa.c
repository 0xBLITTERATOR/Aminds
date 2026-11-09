/*
 * test_cores_fa.c - R0541 T-FA, the field's end (F-A) (specs/denise_core1_host.md 3.1; ADR-0080 D7, RATIFIED by Francesco 2026-10-11,
 * "A-Q2: (a); A-Q1: sì a tutti i gruppi."). docs/prototype/fa_unit.c and docs/gate2_attempt1_evidence/fa_g2.c are its prototypes.
 *
 * INVERTED IN THE COMMIT THAT LANDS D7 (Gate 3 commit 5). Its form at commit 2 asserted today's behaviour - a driver that replays late
 * delivered the same rows but called on_frame 3 of 12 times (run B) and 2 of 12 (parked) - and is kept in git history
 * (docs/gate3/t_fa_commit2.out). Now, with the end-of-field mark in the record, copied into the row and read by the log (D7.1-D7.3), and
 * the wrapping step's wait for every record closed in it (D7.4, A-Q2 (a)):
 *   (1) the same late-replay driver (the deferred schedule, a 1,024-record pool, the log attached by hand, at the end of every step the
 *       wait for every closed record and the drain) calls on_frame as often as the serial logged schedule, at the same step indices, and
 *       its emulated F lines (the exporter's: frame_hash, frame_lines, per-row hashes, audio_samples, closed AFTER the step) equal the
 *       serial schedule's line by line;
 *   (2) THE CORES SCHEDULE PROPER (am_machine_cores_start and a pthread worker, tools/refexport/rx_cores.c): its F lines equal the serial
 *       schedule's line by line, step indices included, on run B (the 585-line step that wraps two fields: F 5 = 789 lines, F 6 = 147),
 *       on run S (a field that wraps ONCE with lines closing after the wrap in the same step: F 1 = 390, F 2 = 234) and on the parked
 *       loop - with a HELD worker (it replays only on a grant from a core-0 wait: the slowest worker, every wait waits) and with seeded
 *       random delays (T-LIVE-1's distribution, seeds 1 and 2, the deadline disabled).
 * [R0555 / ADR-0085 D3, D4, D10.2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."), D11's in-place list: the wrap wait is gone, so an F
 * line reaches the sinks once Denise has replayed its step-group, at a later step: (2) compares the cores F lines with the serial
 * schedule's line by line WITHOUT the step index, over the serial run's lines less the last (the lag at the stop: the final detach delivers
 * the rest, so every row and sample is still compared, by the chain and the counts), and asserts ww = 0 (D3.3). Mutants 9 and 23 are
 * retired (D11). Amended where it lives. Was: the step indices included, ww = the F lines.]
 * A second build with mutant 9 (the wrap wait removed), 16 (the log's marker read from the timing again) or 23 (the wrap wait's target the
 * wrap record) must fail it; 23 fails only on the F lines (run B 624/312, run S 312/312 under it, p_fa_rev2.out).
 */
#define HX_WITH_RX 1
#include "cores_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_den_record_t POOL[1024];
static hx_rec_t SER, LATE, COR;

static void rom_of(int k) { if (k == 0) rom_run_b(ROM); else if (k == 1) rom_run_s(ROM); else rom_parked(ROM); }
/* [R0555] the F lines of b against a, without the step index, over a's lines less the last; -1 when equal */
static long fa_prefix(const hx_rec_t *a, const hx_rec_t *b)
{
    size_t i, n = a->nfl > 0u ? a->nfl - 1u : 0u;
    if (b->nfl < n) return (long)b->nfl;
    for (i = 0; i < n; i++)
        if (a->fl[i].frame_hash != b->fl[i].frame_hash || a->fl[i].audio_hash != b->fl[i].audio_hash || a->fl[i].rows_hash != b->fl[i].rows_hash ||
            a->fl[i].samples != b->fl[i].samples || a->fl[i].lines != b->fl[i].lines) return (long)i;
    return -1L;
}
static int run_serial(hx_rec_t *r, int k)
{
    rom_of(k); hx_rec_init(r, 0);
    return hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, r, &LOG) && hx_run_fields(&M, r, 12u, 0) != 0u;
}
static int run_late(hx_rec_t *r, int k)
{
    rom_of(k); hx_rec_init(r, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, NULL)) return 0;
    if (am_bus_den_defer(&M.bus, POOL, 1024u) != AM_OK) { puts("  setup: am_bus_den_defer refused"); return 0; }
    memset(&LOG, 0, sizeof LOG); M.bus.pres = &LOG;   /* white-box: R-PRES-DEFER's refusal bypassed on purpose (SPEC 3.1) */
    return hx_run_fields(&M, r, 12u, 1) != 0u;
}
static int run_cores(hx_rec_t *r, int k, int mode, uint64_t seed)
{
    rx_cores_cfg_t cfg;
    uint64_t steps;
    rom_of(k); hx_rec_init(r, 0);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    hx_cfg(&cfg, mode, seed);
    if (!hx_cores_begin(&M, &cfg)) return 0;
    steps = hx_run_fields(&M, r, 12u, 0);
    printf("    cores (%s%s): fqw %llu ww %llu mw %llu, ww's ticks %llu\n", mode == RX_DELAY_LOCKSTEP ? "held worker" : "seeded delays, seed ",
           mode == RX_DELAY_LOCKSTEP ? "" : (seed == 1 ? "1" : "2"), (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.ww,
           (unsigned long long)M.bus.mw, (unsigned long long)M.bus.ww_t);
    return hx_cores_end(&M) && steps != 0u;
}

int main(void)
{
    static const char *names[3] = { "run B", "run S", "parked" };
    int k;
    printf("=== R0541 T-FA: the field's end (F-A), inverted with D7 (library: %s) ===\n", R0541_LIB_FLAGS);
    for (k = 0; k < 3; k++) {
        int ok = run_serial(&SER, k);
        long d;
        HX_CHECK(ok, "%s: the serial logged schedule ran 12 fields (%zu F lines)", names[k], SER.nfl);
        if (!ok) continue;
        if (k == 0) {
            HX_CHECK(SER.nfl == 11u && SER.fl[5].lines == 789u && SER.fl[5].frame_hash == 0x865059faef2340a2ull && SER.fl[6].lines == 147u &&
                     SER.g2_total == 0x743b9096bde2dc90ull && SER.chain == 0xe010e31a398619acull,
                     "run B serial: F 5 = 789 lines 865059faef2340a2, F 6 = 147, total 743b9096bde2dc90, row chain e010e31a398619ac (p_fa_rev2.out, p_fa.out)");
        } else if (k == 1) {
            HX_CHECK(SER.nfl >= 3u && SER.fl[1].lines == 390u && SER.fl[2].lines == 234u,
                     "run S serial: F 1 = %u lines, F 2 = %u (390 and 234: the blit's step closes the field and 78 more lines, p_fa_rev2.out)",
                     SER.nfl >= 3u ? SER.fl[1].lines : 0u, SER.nfl >= 3u ? SER.fl[2].lines : 0u);
        } else {
            HX_CHECK(SER.nfl == 12u && SER.g2_total == 0x6453e91863bc4aedull, "parked serial: 12 F lines, total 6453e91863bc4aed (p_fa_rev2.out)");
        }
        ok = run_late(&LATE, k);
        HX_CHECK(ok && LATE.n_frame == SER.n_frame && LATE.nfd == SER.nfd && memcmp(LATE.fd_step, SER.fd_step, SER.nfd * sizeof SER.fd_step[0]) == 0,
                 "%s: (1) the late-replay driver calls on_frame %llu times at the serial schedule's step indices (%llu) - F-A fixed by the mark", names[k],
                 (unsigned long long)LATE.n_frame, (unsigned long long)SER.n_frame);
        {   /* the video half of the F lines: the deferred schedule defers Paula too (her points are the boundary's there, ADR-0067 D3, R0520),
             * so its audio partition is not the serial one - which is why the cores schedule keeps Paula on core 0 (D8.1) and is compared whole below */
            size_t i; int same = ok && LATE.nfl == SER.nfl && LATE.chain == SER.chain;
            for (i = 0; same && i < SER.nfl; i++)
                same = LATE.fl[i].frame_hash == SER.fl[i].frame_hash && LATE.fl[i].lines == SER.fl[i].lines && LATE.fl[i].rows_hash == SER.fl[i].rows_hash && LATE.fl[i].step == SER.fl[i].step;
            HX_CHECK(same, "%s: (1) its F lines' frame hash, lines and per-row hashes equal the serial schedule's line by line, steps included", names[k]);
        }
        ok = run_cores(&COR, k, RX_DELAY_LOCKSTEP, 0u);
        d = ok ? fa_prefix(&SER, &COR) : 0;
        if (ok && d >= 0) { hx_fl_print("serial", &SER, 12); hx_fl_print("cores ", &COR, 12); }
        HX_CHECK(ok && d < 0 && COR.n_frame == SER.n_frame, "%s: (2) the cores schedule with a HELD worker - %zu F lines equal the serial schedule's line by line (frame hash, lines, per-row hashes, samples; R0555: not the step)",
                 names[k], COR.nfl);
        HX_CHECK(ok && COR.chain == SER.chain && COR.n_line == SER.n_line && COR.n_sample == SER.n_sample, "%s: (2) and every row and sample (chain %016llx, %llu rows, %llu samples)",
                 names[k], (unsigned long long)COR.chain, (unsigned long long)COR.n_line, (unsigned long long)COR.n_sample);
        if (k < 2) HX_CHECK(ok && M.bus.ww == 0u && (k == 1 || M.bus.fqw > 0u), "%s: (2) no wrap wait in the %zu wrapping steps (ww %llu: ADR-0085 D3.3); on run B full-queue waits forced (fqw %llu)",
                           names[k], SER.nfl, (unsigned long long)M.bus.ww, (unsigned long long)M.bus.fqw);
        {
            uint64_t seed;
            for (seed = 1u; seed <= 2u; seed++) {
                ok = run_cores(&COR, k, RX_DELAY_LIVE, seed);
                d = ok ? fa_prefix(&SER, &COR) : 0;
                HX_CHECK(ok && d < 0 && COR.chain == SER.chain && COR.n_sample == SER.n_sample,
                         "%s: (2) the cores schedule with seeded delays (seed %llu, %llu delays) - F lines, rows and samples equal the serial schedule's", names[k],
                         (unsigned long long)seed, (unsigned long long)rx_cores_delays());
            }
        }
    }
    return hx_finish("T-FA");
}
