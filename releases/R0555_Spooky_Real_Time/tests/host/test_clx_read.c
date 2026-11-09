/*
 * test_clx_read.c - R0555 T-CLX (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D2, D10.3, D11, RATIFIED by Francesco 2026-11-09,
 * "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). Linked with aminds_machine_cores_switch_check (AM_CORES AM_CORES_SWITCH AM_CORES_CHECK:
 * P1 and P2 asserted at every core-0 wait entry and poll) and tools/refexport/rx_cores.c (the pthread worker, the delay generator).
 *
 * The CLX ROM (r0555_harness.h) runs 40 fields with a machine reset after the step in which the line serial first reaches R5_RESET_AT;
 * every CLXDAT value the guest read is in its buffer. The buffers must be byte-equal across: the serial schedule with the step driver
 * and with the line driver, the deferred schedule (line driver), the cores schedule with the Oracle delays (seed 1) and with the
 * LIVE delays (seed 7), and a SWITCH run (classes P, S, P, ... at each wrapping step; ADR-0085 D4.2's S -> P store of pub, M19: P1
 * aborts without it). D2.3: the value a read returns is a function of the bus process's state alone.
 *
 * --dump (built also as test_clx_dump against the v2.2 tree and, by clx_v21.sh, against the base tree): the serial step driver only,
 * each read printed as "R <index> <value> <crossed>", crossed = 1 iff the read's bus cycle lies at or after the first line end of its
 * step (from the bus trace) - D2.4's case, where v2.2 returns lines U+1..L-2 earlier than v2.1.
 */
#ifndef R5_DUMP_ONLY
#define HX_WITH_RX 1
#endif
#include "r0555_harness.h"

#define R5_FIELDS   40u
#define R5_RESET_AT 6340u   /* a line serial in field 20 (312.5 lines a field): the machine reset follows the step that reaches it */
static am_machine_t M;
static unsigned char ROM[262144];
#ifndef R5_DUMP_ONLY
static am_present_log_t LOG;
static am_den_record_t POOL[1024];
static hx_rec_t REC;
static am_line_t LINE;
static uint16_t BUF[6][131072];
static uint32_t NB[6];
#endif
static am_bus_trace_record_t TR[8192];
static am_bus_trace_t TRACE;

static int boot(void)
{
    rom_clx(ROM);
    return hx_boot(&M, ROM, sizeof ROM, NULL);
}
#ifndef R5_DUMP_ONLY
static void keep(int k) { uint32_t i; NB[k] = r5_reads(&M); for (i = 0; i < NB[k] && i < 131072u; i++) BUF[k][i] = r5_read_at(&M, i); }
#endif
static int reset_point(uint64_t s0, uint64_t s1) { return s0 < R5_RESET_AT && s1 >= R5_RESET_AT; }

/* the serial step driver; dump != 0: the trace attached, each read printed with its crossed flag */
static int run_serial_steps(int dump)
{
    uint64_t steps = 0; uint32_t printed = 0;
    if (!boot()) return 0;
    if (dump) { memset(&TRACE, 0, sizeof TRACE); if (am_bus_trace_attach(&M.bus, &TRACE, TR, 8192u) != AM_OK) { puts("trace refused"); return 0; } }
    while (M.bus.fields_closed < R5_FIELDS && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial, c0 = M.timing.cck, h0 = M.timing.hpos;
        uint32_t i;
        if (dump) TRACE.count = 0u;
        if (am_machine_step(&M) != AM_OK) { printf("  serial step %llu failed\n", (unsigned long long)steps); return 0; }
        if (dump) {
            unsigned got = 0;
            if (TRACE.dropped != 0u) { puts("trace dropped records"); return 0; }
            for (i = 0; i < TRACE.count; i++) {
                const am_bus_trace_record_t *t = &TR[i];
                if (t->kind != AM_BUS_TRACE_CYCLE || t->is_write || (t->address & 0x00FFFFFEu) != 0x00DFF00Eu) continue;
                got++;
                if (got == 1u) {
                    uint32_t p = M.cpu.a[0] - 2u;   /* move.w $0E(a6),(a0)+ : the value just stored */
                    const unsigned char *c = &M.memory.chip[p & 0x7FFFFu];
                    printf("R %u %04x %d\n", (unsigned)printed, (unsigned)((c[0] << 8) | c[1]), t->cck >= c0 + (227u - h0) ? 1 : 0);
                    printed++;
                }
            }
            if (got > 1u) { printf("trace: %u CLXDAT reads in step %llu\n", got, (unsigned long long)steps); return 0; }
        }
        if (reset_point(s0, M.bus.den_serial) && am_machine_reset(&M) != AM_OK) { puts("  the machine reset failed"); return 0; }
        steps++;
    }
    if (dump) printf("END %u reads %llu steps\n", (unsigned)printed, (unsigned long long)steps);
    return M.bus.fields_closed >= R5_FIELDS;
}

#ifndef R5_DUMP_ONLY
static int run_lines(int deferred)
{
    uint64_t n = 0;
    if (!boot()) return 0;
    if (deferred && am_bus_den_defer(&M.bus, POOL, 1024u) != AM_OK) { puts("  am_bus_den_defer refused"); return 0; }
    memset(&LINE, 0, sizeof LINE);
    if (am_line_attach(&M, &LINE) != AM_OK) { puts("  am_line_attach refused"); return 0; }
    while (M.bus.fields_closed < R5_FIELDS && n < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial;
        if (am_machine_line(&M, &LINE) != AM_OK) { printf("  line %llu failed\n", (unsigned long long)n); (void)am_line_detach(&M, &LINE); return 0; }
        if (reset_point(s0, M.bus.den_serial) && am_machine_reset(&M) != AM_OK) { puts("  the machine reset failed"); (void)am_line_detach(&M, &LINE); return 0; }
        n++;
    }
    (void)am_line_detach(&M, &LINE);
    return 1;
}
/* the cores schedule, the step driver; switch_run: P, S, P, ... at each wrapping step */
static int run_cores(int mode, uint64_t seed, int switch_run, uint64_t *merge_entries, uint64_t *mw)
{
    rx_cores_cfg_t cfg; uint64_t steps = 0; int p = 1;
    hx_rec_init(&REC, 0);
    if (!boot() || !hx_attach(&M, &REC, &LOG)) return 0;
    hx_cfg(&cfg, mode, seed);
    if (!hx_cores_begin(&M, &cfg)) return 0;
    while (M.bus.fields_closed < R5_FIELDS && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial; am_status_t st = am_machine_step(&M);
        if (st != AM_OK) { printf("  cores step %llu returned %d (stall %s)\n", (unsigned long long)steps, (int)st, am_cores_wait_name(M.bus.stall.name)); (void)hx_cores_end(&M); return 0; }
        if (switch_run && M.bus.step_wrapped) { p = !p; if (am_machine_cores_set_class(&M, p) != AM_OK) { puts("  set_class refused"); (void)hx_cores_end(&M); return 0; } }
        if (reset_point(s0, M.bus.den_serial) && am_machine_reset(&M) != AM_OK) { puts("  the machine reset failed"); (void)hx_cores_end(&M); return 0; }
        hx_after_step(&REC);
        steps++;
    }
    *merge_entries = M.bus.wait_n[AM_CORES_W_MERGE]; *mw = M.bus.mw;
    if (switch_run && !M.bus.den_cores && am_machine_cores_set_class(&M, 1) != AM_OK) { /* the end in P is not required */ }
    return hx_cores_end(&M);
}
#endif

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--dump") == 0) return run_serial_steps(1) ? 0 : 1;
#ifdef R5_DUMP_ONLY
    puts("test_clx_dump: --dump only"); return 2;
#else
    {
        static const char *nm[6] = { "serial (step driver)", "serial (line driver)", "deferred (line driver, pool 1,024)", "cores, Oracle delays seed 1",
                                     "cores, LIVE delays seed 7", "cores, SWITCH run (P,S,P,... at each wrap)" };
        uint64_t me[6] = { 0 }, mw[6] = { 0 }; uint32_t nz = 0, i; int k, ok[6];
        printf("=== R0555 T-CLX: CLXDAT at the read, every schedule (library: %s) ===\n", R0555_LIB_FLAGS);
        ok[0] = run_serial_steps(0); keep(0);
        HX_CHECK(ok[0] && M.chipset.den_record_overflow == 0u, "serial (step driver): %u reads over %u fields, a machine reset at serial %u", NB[0], R5_FIELDS, R5_RESET_AT);
        for (i = 0; i < NB[0]; i++) if (BUF[0][i] != 0u) nz++;
        HX_CHECK(NB[0] >= 2000u && nz >= 100u, "the programme reads and collides: %u reads, %u of them non-zero", NB[0], nz);
        ok[1] = run_lines(0); keep(1);
        ok[2] = run_lines(1); keep(2);
        ok[3] = run_cores(RX_DELAY_ORACLE, 1u, 0, &me[3], &mw[3]); keep(3);
        ok[4] = run_cores(RX_DELAY_LIVE, 7u, 0, &me[4], &mw[4]); keep(4);
        ok[5] = run_cores(RX_DELAY_NONE, 0u, 1, &me[5], &mw[5]); keep(5);
        for (k = 1; k < 6; k++) {
            uint32_t d = 0, first = 0xFFFFFFFFu;
            for (i = 0; i < NB[0] && i < NB[k]; i++) if (BUF[k][i] != BUF[0][i]) { d++; if (first == 0xFFFFFFFFu) first = i; }
            HX_CHECK(ok[k] && NB[k] == NB[0] && d == 0u, "%s: %u reads, every value equal to the serial step driver's (%u differ, first %d)", nm[k], NB[k], d, first == 0xFFFFFFFFu ? -1 : (int)first);
            if (k >= 3) HX_CHECK(ok[k] && me[k] > 0u, "%s: the read's merge wait entered %llu times (wait_n[MERGE], D10.3); mw %llu", nm[k], (unsigned long long)me[k], (unsigned long long)mw[k]);
        }
    }
    return hx_finish("T-CLX");
#endif
}
