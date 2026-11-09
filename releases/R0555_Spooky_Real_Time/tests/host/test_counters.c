/*
 * test_counters.c - R0555's counters on a title (specs/denise_behind_by_the_queue.md section 2, "Longest step"; ADR-0085 D4.7, D4.8, D10.3,
 * RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). A Gate 3 instrument run by counters_r0555.sh, outside
 * ctest. Linked with aminds_machine_cores and the pthread worker of tools/refexport/rx_cores.c.
 *
 *   test_counters <title> <fields> serial   the step driver on the serial schedule: the longest step's lines M (D4.7: asserted <= 270
 *                                           on the acceptance set by the script), the log's peaks
 *   test_counters <title> <fields> cores    the same on the cores schedule (pthread worker, no injected delay): M, the log's row and
 *                                           sample peaks (bounds 857 and 3,428), the pending marks' peak right after a push (bound 1,031),
 *                                           inline_drains (0 required), fqw
 * <title>: state_of_the_art, capricorn_one, workbench_13, spooky (the diskettes and the Kickstart ROM read in place, never copied).
 * Prints one line: "COUNTERS <title> <mode> fields=N steps=N M=N rows=N smp=N marks=N inline=N fqw=N overflow=N".
 */
#define HX_WITH_RX 1
#include "r0555_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static hx_rec_t REC;
static am_disk_medium_t MED;

int main(int argc, char **argv)
{
    int t = -1, cores, ok = 1; uint64_t fields, steps = 0, maxl = 0; uint32_t mpk = 0; size_t n = 0;
    if (argc != 4) { puts("usage: test_counters <title> <fields> serial|cores"); return 2; }
    if (strcmp(argv[1], "state_of_the_art") == 0) t = 0; else if (strcmp(argv[1], "capricorn_one") == 0) t = 1;
    else if (strcmp(argv[1], "workbench_13") == 0) t = 2; else if (strcmp(argv[1], "spooky") == 0) t = 3;
    if (t < 0) { puts("unknown title"); return 2; }
    fields = strtoull(argv[2], NULL, 10); cores = strcmp(argv[3], "cores") == 0;
    if (!hx_load_rom()) return 1;
    if (t < 3) { if (!hx_load_adf(t, &MED)) return 1; }
    else {
        if (!hx_read_file(HX_ADF_DIR "spooky_town_fixed.adf", MED.bytes, sizeof MED.bytes, &n) || n != AM_DISK_MEDIUM_BYTES) { puts("  [FAIL] the Spooky Town diskette is required"); return 1; }
    }
    hx_rec_init(&REC, 0);
    if (!hx_boot(&M, hx_rom, hx_rom_len, &MED) || !hx_attach(&M, &REC, &LOG)) return 1;
    if (cores) { rx_cores_cfg_t cfg; hx_cfg(&cfg, RX_DELAY_NONE, 0u); cfg.watchdog_s = 120u; if (!hx_cores_begin(&M, &cfg)) return 1; }
    while (M.bus.fields_closed < fields && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial; uint32_t r0 = LOG.mk_r, w0 = LOG.mk_w;
        am_status_t st = am_machine_step(&M);
        if (st != AM_OK) { printf("  step %llu returned %d\n", (unsigned long long)steps, (int)st); ok = 0; break; }
        if (M.bus.den_serial - s0 > maxl) maxl = M.bus.den_serial - s0;
        if (LOG.mk_w != w0 && LOG.mk_w - r0 > mpk) mpk = LOG.mk_w - r0;
        hx_after_step(&REC);
        steps++;
    }
    printf("COUNTERS %s %s fields=%llu steps=%llu M=%llu rows=%u smp=%u marks=%u inline=%llu fqw=%llu overflow=%u\n", argv[1], argv[3],
           (unsigned long long)M.bus.fields_closed, (unsigned long long)steps, (unsigned long long)maxl, LOG.row_peak, LOG.smp_peak, mpk,
           (unsigned long long)LOG.inline_drains, (unsigned long long)(cores ? M.bus.fqw : 0u), (unsigned)M.chipset.den_record_overflow);
    if (cores) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    return ok ? 0 : 1;
}
