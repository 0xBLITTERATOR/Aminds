/*
 * test_marks.c - R0555 T-MARKS (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D4.3, D4.8, D11, RATIFIED by Francesco 2026-11-09,
 * "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). Linked with aminds_machine_cores; a scripted single-thread worker (r0555_harness.h).
 *
 * The mark ring's worst case on the host: the parked loop with both sinks (a sample every 64 colour clocks, a row every line), the
 * worker replaying ONLY inside core 0's waits, one record a poll - so the pool is full (Denise 255 records behind) and every line has a
 * row-mark and a samples-only mark pending; 30 fields on the step driver (the board's read), then 10 on the line driver (the exporter's:
 * a hold lasts the advance). Asserted: the largest pending count right after a push (mk_w - mk_r_before) is at most 4P + 7 = 1,031 and at
 * least 400 (the pool really full), den_record_overflow 0, fqw > 0, and the per-sink streams equal the serial run's. M4 (no coalescing:
 * one samples-only mark a step) overflows the ring; M11 (a) (the ring below the bound) fails the build (the _Static_assert).
 */
#define HX_WITH_RX 1
#include "r0555_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR;
static am_line_t LINE;
static uint32_t PEAK;

static int run(hx_rec_t *r, int cores, uint64_t *fqw)
{
    r5_drive_t d; uint64_t steps = 0; int ok = 1;
    rom_parked(ROM); hx_rec_init(r, 1); memset(&d, 0, sizeof d);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores && !r5_script_start(&M, 0u, 0u, 0u, 1u)) { puts("  cores start refused"); return 0; }
    PEAK = 0;
    while (M.bus.fields_closed < 30u && steps < HX_STEP_CAP) {
        uint32_t r0 = LOG.mk_r, w0 = LOG.mk_w;
        r->step = steps;
        if (am_machine_step(&M) != AM_OK) { printf("  step %llu failed (overflow %u)\n", (unsigned long long)steps, (unsigned)M.chipset.den_record_overflow); ok = 0; break; }
        if (LOG.mk_w != w0 && LOG.mk_w - r0 > PEAK) PEAK = LOG.mk_w - r0;
        hx_after_step(r);
        steps++;
    }
    memset(&LINE, 0, sizeof LINE);
    if (ok && am_line_attach(&M, &LINE) != AM_OK) { puts("  am_line_attach refused"); ok = 0; }
    while (ok && M.bus.fields_closed < 40u) {
        uint32_t r0 = LOG.mk_r, w0 = LOG.mk_w;
        r->step = steps++;
        if (am_machine_line(&M, &LINE) != AM_OK) { printf("  line failed (overflow %u)\n", (unsigned)M.chipset.den_record_overflow); ok = 0; break; }
        if (LOG.mk_w != w0 && LOG.mk_w - r0 > PEAK) PEAK = LOG.mk_w - r0;   /* an advance's pushes after its first read (bounded below by the step's) */
        hx_after_step(r);
    }
    (void)am_line_detach(&M, &LINE);
    *fqw = cores ? M.bus.fqw : 0u;
    if (!hx_detach(&M)) ok = 0;
    if (cores && am_machine_cores_stop(&M) != AM_OK) ok = 0;
    return ok && M.chipset.den_record_overflow == 0u;
}

int main(void)
{
    uint64_t f0 = 0, f1 = 0; uint32_t sp;
    printf("=== R0555 T-MARKS: the mark ring's worst case, the pool full (library: %s) ===\n", R0555_LIB_FLAGS);
    HX_CHECK(run(&SER, 0, &f0), "serial: 40 fields, %zu events", SER.nev);
    sp = PEAK;
    HX_CHECK(sp == 0u, "serial: no mark is ever pushed (the drain is today's; peak %u)", sp);
    HX_CHECK(run(&COR, 1, &f1), "cores, a worker that replays only inside core 0's waits: 40 fields, den_record_overflow 0");
    HX_CHECK(PEAK <= 4u * AM_DEN_POOL + 7u && PEAK >= 400u, "the largest pending mark count right after a push is %u: at most 4P + 7 = %u (D4.8) and at least 400 (the pool full)",
             PEAK, 4u * AM_DEN_POOL + 7u);
    HX_CHECK(f1 > 0u, "the full-queue wait waited %llu times (Denise 255 records behind)", (unsigned long long)f1);
    HX_CHECK(r5_sink_streams_equal(&SER, &COR, SER.nev, COR.nev), "the per-sink streams (rows with their markers; samples) equal the serial run's");
    HX_CHECK(r5_fl_prefix(&SER, &COR, 2u, 0) < 0, "the F lines (the exporter's emulation) equal the serial run's line by line, its last two excepted (the lag at the stop; %zu and %zu)", SER.nfl, COR.nfl);
    return hx_finish("T-MARKS");
}
