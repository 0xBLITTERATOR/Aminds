/*
 * test_hold.c - R0555 T-HOLD and T-WRAP32 (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D4.4-D4.6, D4.9, D6.2, D11, RATIFIED by
 * Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"). Linked with aminds_machine_cores_switch (the K-like case (f) needs
 * am_machine_cores_set_class) and the pthread worker of tools/refexport/rx_cores.c (case (a)); the other cases use the scripted worker.
 *
 *   (a) run B (585 lines, two wraps in one step), the step driver, cores with the Oracle delays against serial: the F lines equal (both
 *       markers of the step travel in one group; M3 splits them);
 *   (b) a delay then a 128 x 64-word four-channel blit (a step of about 144 lines across a wrap), the worker replaying only inside core
 *       0's waits and everything after a step that closed 50 lines or more: the previous field's end and the long step's are both
 *       deliverable at one read (a chained hold): they reach the sinks at two consecutive reads, and the F lines equal the serial run's;
 *   (c) as (b), with am_machine_reset at the read after the long step: the reset's drain delivers the held field end (entry_epoch advanced
 *       at the reset's entry, D4.5; M2), so field_done is set when the reset returns (D4.6 (b), D6.2), and the F lines equal the serial run
 *       with the same reset;
 *   (d) the parked loop, 60 fields, the line driver (the exporter's read), a worker lagging 3-40 lines: the F lines (samples counted)
 *       equal the serial run's - F8's 4-sample case (M1, M5);
 *   (e) the same lag; at field 7 the audio sink and at field 9 the display sink replaced by second recorders: each outgoing recorder holds
 *       exactly the serial run's stream up to the change, each incoming one the rest (D4.6 (c), drain-sink on audio: M14);
 *   (f) a K-like SWITCH run (P, S alternating at each wrapping step) with a lagging worker: the F lines equal the serial run's (the cores
 *       drain is active in S fields too, D4.2: M20);
 *   (g) T-WRAP32: (d) with the log's four counters set to 2^32 - 3,000 after the start: the F lines equal (d)'s serial (M18);
 *   (h) D4.9's latency bound where it is deterministic: after the first wrap the machine is switched to S (core 0 replays inline, so every
 *       close is replayed at the step's own drain): from there each F line is closed at the SAME step as on the serial schedule - an item
 *       reaches its sink at the first driver read after its line is replayed (M5, the push after the drain, delays every group by a read).
 */
#define HX_WITH_RX 1
#include "r0555_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static hx_rec_t SER, COR, SER2, COR2;
static am_line_t LINE;

static void rom_hold_b(unsigned char *rom, uint32_t delay) { asm_t a; rom_init(&a, rom); rom_delay(&a, delay); rom_nasty_blit4(&a, 0x0FCA, 0x2000); rom_park(&a); }

/* ---- (a) */
static int case_a(hx_rec_t *r, int cores)
{
    rx_cores_cfg_t cfg; r5_drive_t d; int ok;
    rom_run_b(ROM); hx_rec_init(r, 0); memset(&d, 0, sizeof d);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores) { hx_cfg(&cfg, RX_DELAY_ORACLE, 1u); if (!hx_cores_begin(&M, &cfg)) return 0; }
    ok = r5_run_steps(&M, r, 12u, &d, NULL, NULL);
    return (cores ? hx_cores_end(&M) : hx_detach(&M)) && ok;
}
/* ---- (b), (c): returns the long step's index; reset != 0: am_machine_reset at the read after it */
static int case_b(hx_rec_t *r, int cores, uint32_t delay, int reset, uint64_t *long_step, int *done_after_reset)
{
    uint64_t steps = 0; int ok = 1;
    rom_hold_b(ROM, delay); hx_rec_init(r, 0); *long_step = 0; *done_after_reset = -1;
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores && !r5_script_start(&M, 0u, 0u, 50u, 1u)) return 0;
    while (M.bus.fields_closed < 6u && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial;
        r->step = steps;
        if (am_machine_step(&M) != AM_OK) { printf("  (b) step %llu failed\n", (unsigned long long)steps); ok = 0; break; }
        if (cores) r5_script_between(&M, M.bus.den_serial - s0);
        hx_after_step(r);
        if (M.bus.den_serial - s0 >= 50u && *long_step == 0u) {
            *long_step = steps;
            if (reset) {
                if (am_machine_reset(&M) != AM_OK) { puts("  (c) the reset failed"); ok = 0; break; }
                *done_after_reset = r->field_done;
                hx_after_step(r);   /* the driver reads after the call (D6.2) */
            }
        }
        steps++;
    }
    if (!hx_detach(&M)) ok = 0;
    if (cores && am_machine_cores_stop(&M) != AM_OK) ok = 0;
    return ok;
}
static int chained(const hx_rec_t *r, uint64_t long_step)
{
    size_t i;
    for (i = 0; i + 1 < r->nfl; i++) if (r->fl[i].step == long_step && r->fl[i + 1].step == long_step + 1u) return 1;
    return 0;
}
/* ---- (d), (f), (g): the parked loop, the line driver, a lagging worker; sw: the K-like switch; wrap32: the counters near 2^32 */
static int case_d(hx_rec_t *r, int cores, int sw, int wrap32)
{
    r5_drive_t d; uint64_t n = 0; int ok = 1, p = 1;
    rom_parked(ROM); hx_rec_init(r, 0); memset(&d, 0, sizeof d);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    memset(&LINE, 0, sizeof LINE);
    if (am_line_attach(&M, &LINE) != AM_OK) return 0;
    if (cores) {
        if (!r5_script_start(&M, 3u, 40u, 0u, 5u)) { (void)am_line_detach(&M, &LINE); return 0; }
        if (wrap32) { LOG.smp_r = LOG.smp_w = 0xFFFFF448u; LOG.row_r = LOG.row_w = 0xFFFFF448u; }   /* consistent: both counters equal */
    }
    while (M.bus.fields_closed < 60u && n < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial;
        r->step = n;
        if (am_machine_line(&M, &LINE) != AM_OK) { printf("  (d) line %llu failed (stall %s)\n", (unsigned long long)n, am_cores_wait_name(M.bus.stall.name)); ok = 0; break; }
        if (cores) r5_script_between(&M, M.bus.den_serial - s0);
        if (sw && M.bus.step_wrapped) { p = !p; if (am_machine_cores_set_class(&M, p) != AM_OK) { puts("  (f) set_class refused"); ok = 0; break; } }
        hx_after_step(r);
        n++;
    }
    (void)am_line_detach(&M, &LINE);
    if (!hx_detach(&M)) ok = 0;
    if (cores && am_machine_cores_stop(&M) != AM_OK) ok = 0;
    if (wrap32 && ok) printf("    (g) the sample counter ended at %u (crossed 2^32: %s)\n", LOG.smp_r, LOG.smp_r < 0xFFFFF448u ? "yes" : "no");
    return ok;
}
/* ---- (h): the step driver; cores switched to S at the first wrap, kept S */
static int case_h(hx_rec_t *r, int cores, uint64_t *switch_step)
{
    r5_drive_t d; uint64_t steps = 0; int ok = 1, sw = 0;
    rom_parked(ROM); hx_rec_init(r, 0); memset(&d, 0, sizeof d); *switch_step = 0;
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r, &LOG)) return 0;
    if (cores && !r5_script_start(&M, 3u, 40u, 0u, 11u)) return 0;
    while (M.bus.fields_closed < 20u && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial;
        r->step = steps;
        if (am_machine_step(&M) != AM_OK) { ok = 0; break; }
        if (cores && !sw) r5_script_between(&M, M.bus.den_serial - s0);
        if (cores && !sw && M.bus.step_wrapped) { if (am_machine_cores_set_class(&M, 0) != AM_OK) { ok = 0; break; } sw = 1; *switch_step = steps; }
        hx_after_step(r);
        steps++;
    }
    if (!hx_detach(&M)) ok = 0;
    if (cores && am_machine_cores_stop(&M) != AM_OK) ok = 0;
    return ok && (!cores || sw);
}

/* ---- (e): two recorders a run; the audio sink replaced at field 7, the display sink at field 9, at the same step on both schedules */
static am_display_sink_t DS2; static am_audio_sink_t AS2;
static int case_e(hx_rec_t *r1, hx_rec_t *r2, int cores)
{
    uint64_t steps = 0; int ok = 1, a_done = 0, d_done = 0;
    rom_parked(ROM); hx_rec_init(r1, 1); hx_rec_init(r2, 1);
    if (!hx_boot(&M, ROM, sizeof ROM, NULL) || !hx_attach(&M, r1, &LOG)) return 0;
    DS2.on_line = hx_on_line; DS2.on_frame = hx_on_frame; DS2.ctx = r2; AS2.on_sample = hx_on_sample; AS2.ctx = r2;
    if (cores && !r5_script_start(&M, 3u, 40u, 0u, 9u)) return 0;
    while (M.bus.fields_closed < 12u && steps < HX_STEP_CAP) {
        uint64_t s0 = M.bus.den_serial;
        r1->step = r2->step = steps;
        if (!a_done && M.bus.fields_closed >= 7u && M.timing.vpos == 100u) { a_done = 1; if (am_machine_attach_audio_sink(&M, &AS2) != AM_OK) { puts("  (e) audio change refused"); ok = 0; break; } }
        if (!d_done && M.bus.fields_closed >= 9u && M.timing.vpos == 150u) { d_done = 1; if (am_machine_attach_display_sink(&M, &DS2) != AM_OK) { puts("  (e) display change refused"); ok = 0; break; } }
        if (am_machine_step(&M) != AM_OK) { ok = 0; break; }
        if (cores) r5_script_between(&M, M.bus.den_serial - s0);
        steps++;
    }
    if (!hx_detach(&M)) ok = 0;
    if (cores && am_machine_cores_stop(&M) != AM_OK) ok = 0;
    return ok && a_done && d_done;
}

int main(void)
{
    static const uint32_t delays[4] = { 14000u, 12000u, 10000u, 8000u };
    uint64_t ls_s = 0, ls_c = 0; int das = -1, dac = -1, any_chain = 0; unsigned k; long dif;
    printf("=== R0555 T-HOLD: the hold, one field-end group a read (library: %s) ===\n", R0555_LIB_FLAGS);
    /* (a) */
    HX_CHECK(case_a(&SER, 0) && case_a(&COR, 1), "(a) run B: serial %zu F lines, cores (Oracle delays) %zu", SER.nfl, COR.nfl);
    dif = r5_fl_prefix(&SER, &COR, 1u, 0);
    HX_CHECK(dif < 0, "(a) the two-wrap step's F lines: equal line by line (first difference %ld)", dif);
    /* (b) */
    for (k = 0; k < 4u; k++) {
        int ok = case_b(&SER, 0, delays[k], 0, &ls_s, &das) && case_b(&COR, 1, delays[k], 0, &ls_c, &dac);
        int ch = chained(&COR, ls_c);
        dif = r5_fl_prefix(&SER, &COR, 1u, 0);
        HX_CHECK(ok && dif < 0 && ls_s == ls_c && ls_s != 0u, "(b) delay %u: the long step is step %llu; the F lines equal the serial run's (%zu, %zu; first difference %ld); a chained hold: %s",
                 delays[k], (unsigned long long)ls_c, SER.nfl, COR.nfl, dif, ch ? "yes" : "no");
        if (ch) any_chain = 1;
        if (ch) {
            /* (c) at this delay */
            int ok2 = case_b(&SER2, 0, delays[k], 1, &ls_s, &das) && case_b(&COR2, 1, delays[k], 1, &ls_c, &dac);
            dif = r5_fl_prefix(&SER2, &COR2, 1u, 0);
            HX_CHECK(ok2 && dac == 1 && dif < 0, "(c) delay %u, am_machine_reset at the read after the long step: the reset's drain delivered the held field end (field_done %d when it returned; serial %d); the F lines equal the serial run with the same reset (first difference %ld)",
                     delays[k], dac, das, dif);
            break;
        }
    }
    HX_CHECK(any_chain, "(b) two field-end groups were deliverable at one read and reached the sinks at two consecutive reads");
    /* (d) */
    HX_CHECK(case_d(&SER, 0, 0, 0) && case_d(&COR, 1, 0, 0), "(d) the parked loop, the line driver: serial %zu F lines, cores (lag 3-40) %zu", SER.nfl, COR.nfl);
    dif = r5_fl_prefix(&SER, &COR, 1u, 0);
    HX_CHECK(dif < 0, "(d) every F line (rows, samples, counts) equal to the serial run's (first difference %ld)", dif);
    /* (g) */
    HX_CHECK(case_d(&COR, 1, 0, 1), "(g) T-WRAP32: the same run with the log's counters at 2^32 - 3,000");
    dif = r5_fl_prefix(&SER, &COR, 1u, 0);
    HX_CHECK(dif < 0, "(g) the F lines equal the serial run's across the 2^32 wrap (first difference %ld)", dif);
    /* (f) */
    HX_CHECK(case_d(&COR, 1, 1, 0), "(f) a K-like SWITCH run (P, S alternating at each wrap), lag 3-40 in the P fields: %zu F lines", COR.nfl);
    dif = r5_fl_prefix(&SER, &COR, 1u, 0);
    HX_CHECK(dif < 0, "(f) the F lines equal the serial run's (first difference %ld)", dif);
    /* (h) */
    {
        uint64_t sws = 0, swc = 0; size_t i, from = 0, same = 0, cmp = 0;
        int ok = case_h(&SER, 0, &sws) && case_h(&COR, 1, &swc);
        for (i = 0; i < COR.nfl && COR.fl[i].step <= swc + 1u; i++) from = i + 1u;   /* the F lines closed after the switch's read */
        for (i = from + 1u; i < SER.nfl && i < COR.nfl; i++) { cmp++; if (SER.fl[i].step == COR.fl[i].step && SER.fl[i].frame_hash == COR.fl[i].frame_hash) same++; }
        HX_CHECK(ok && cmp >= 15u && same == cmp, "(h) after the switch to S at step %llu, every F line of the serial run's (%zu compared) is closed at the same step and with the same frame hash (%zu equal): D4.9's latency bound",
                 (unsigned long long)swc, cmp, same);
    }
    /* (e) */
    HX_CHECK(case_e(&SER, &SER2, 0) && case_e(&COR, &COR2, 1), "(e) the sinks replaced at fields 7 (audio) and 9 (display), serial and cores (lag 3-40)");
    HX_CHECK(r5_sink_streams_equal(&SER, &COR, SER.nev, COR.nev), "(e) the outgoing recorder's streams equal the serial run's (%zu, %zu events)", SER.nev, COR.nev);
    HX_CHECK(r5_sink_streams_equal(&SER2, &COR2, SER2.nev, COR2.nev), "(e) the incoming recorder's streams equal the serial run's (%zu, %zu events)", SER2.nev, COR2.nev);
    return hx_finish("T-HOLD");
}
