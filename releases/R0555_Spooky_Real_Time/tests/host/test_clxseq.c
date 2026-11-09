/*
 * test_clxseq.c - R0555 T-CLXSEQ (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D1.4, D10.1, D11, RATIFIED by Francesco
 * 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). Linked with aminds_machine_cores_check (P1 and P2 at every wait) and the
 * pthread worker of tools/refexport/rx_cores.c.
 *
 * D1.4's loss of coverage, replaced: under D2 the schedules' collision computations are compared only where a program reads CLXDAT.
 * The CLX ROM reads CLXDAT about once a line while it switches PF1-PF2 collisions on and off; 2,000 fields with a line attached, the
 * line driver (the exporter's), serial against cores with the Oracle delays (D10.6 (c)): every barrier hash (clxdat and clx_merged in
 * group 0, ADR-0085 D2.5) equal over the serial run's length.
 */
#define HX_WITH_RX 1
#include "r0555_harness.h"

#define R5_SEQ_FIELDS 2000u
#define R5_SEQ_CAP 700000u
static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t REC;
static am_line_t LINE;
static uint64_t BAR[2][R5_SEQ_CAP];
static size_t NBAR[2];
static int g_k;
static void on_bar(void *ctx, uint32_t frame, uint16_t vpos, uint64_t line_index, uint64_t hash)
{
    (void)ctx; (void)frame; (void)vpos; (void)line_index;
    if (NBAR[g_k] < R5_SEQ_CAP) BAR[g_k][NBAR[g_k]] = hash;
    NBAR[g_k]++;
}
static int run(int cores, uint64_t *reads, uint64_t *merge_entries)
{
    rx_cores_cfg_t cfg; r5_drive_t d; int ok;
    g_k = cores; NBAR[cores] = 0;
    rom_clx(ROM); hx_rec_init(&REC, 0); memset(&d, 0, sizeof d);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, &REC, &LOG)) return 0;
    memset(&LINE, 0, sizeof LINE); LINE.on_barrier = on_bar;
    if (am_line_attach(&M, &LINE) != AM_OK) { puts("  am_line_attach refused"); return 0; }
    if (cores) { hx_cfg(&cfg, RX_DELAY_ORACLE, 1u); if (!hx_cores_begin(&M, &cfg)) return 0; }
    ok = r5_run_lines(&M, &LINE, &REC, R5_SEQ_FIELDS, &d);
    *reads = M.bus.wait_n[AM_CORES_W_MERGE];   /* entries of the read's wait: one a read once den_serial >= 3 (cores only) */
    *merge_entries = *reads;
    (void)am_line_detach(&M, &LINE);
    if (cores) ok = hx_cores_end(&M) && ok; else ok = hx_detach(&M) && ok;
    return ok;
}

int main(void)
{
    uint64_t r0 = 0, r1 = 0, m0 = 0, m1 = 0; size_t i, n, d = 0, first = (size_t)-1;
    int ok0, ok1;
    printf("=== R0555 T-CLXSEQ: CLXDAT read about once a line, the barrier streams of serial and cores (library: %s) ===\n", R0555_LIB_FLAGS);
    ok0 = run(0, &r0, &m0);
    HX_CHECK(ok0 && NBAR[0] > 600000u && NBAR[0] <= R5_SEQ_CAP, "serial: %u fields, %zu barriers", R5_SEQ_FIELDS, NBAR[0]);
    ok1 = run(1, &r1, &m1);
    HX_CHECK(ok1 && NBAR[1] >= NBAR[0], "cores (Oracle delays, seed 1): %zu barriers, at least the serial run's (D10.1)", NBAR[1]);
    HX_CHECK(m1 >= 300000u, "cores: the read's merge wait entered %llu times (one a CLXDAT read; at least 300,000 over 2,000 fields)", (unsigned long long)m1);
    n = NBAR[0] < R5_SEQ_CAP ? NBAR[0] : R5_SEQ_CAP;
    for (i = 0; i < n; i++) if (BAR[0][i] != BAR[1][i]) { d++; if (first == (size_t)-1) first = i; }
    HX_CHECK(ok0 && ok1 && d == 0u, "every barrier hash of the serial run's %zu equal in the cores run (%zu differ, first %ld): the collision computation compared on every line",
             n, d, first == (size_t)-1 ? -1L : (long)first);
    return hx_finish("T-CLXSEQ");
}
