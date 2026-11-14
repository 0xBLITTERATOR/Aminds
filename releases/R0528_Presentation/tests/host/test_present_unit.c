/* R0528 (ADR-0072) - the presentation log: T-FULL, T-SINKRESET, T-NOLOG (specification section 5; this release's own tests).
 *
 * The machines and the logs are STATIC storage (a machine is 1.49 MB and a log 0.96 MB; three machines on a stack were already
 * the frame limit's edge, Gate 0 X8). The synthetic ROMs are R0522's recipe (synth_rom.h cites its origin).
 *
 *   T-FULL     (a) a step that closes more than AM_PRES_ROWS rows on the shipped log (R0522's run B: a step across two field wraps,
 *                  585 lines; [R0555 / ADR-0085 D4.7, D11 (RATIFIED 2026-11-09): the shipped log is 1,024 rows, so the step is R0541's
 *                  run F, 1,170 lines in one step - the four-channel blit, reproduced below; was run B on the 512-row log]): inline
 *                  drains happen, the two sinks' streams equal the same ROM's on a machine without a log, no AM_ERROR_CAPACITY;
 *              (b) a log filled by a driver that never drains (am_bus_elapse): inline drains, then nothing lost;
 *              (c) the branch D4 calls unreachable through the machine API - still full after the drain - driven through the one
 *                  route that reaches the producer while the drain runs, am_bus_paula_sync called from inside on_sample: it raises
 *                  den_record_overflow, appends nothing, and the sink still gets every sample the ring held;
 *              (d) the drain's slot discipline: inside on_line, log->row_r names the row being delivered and line->colour
 *                  aliases that slot; inside on_sample, log->smp_r names the sample - the indices move AFTER the callback.
 *   T-SINKRESET from inside each of on_line, on_frame, on_sample: am_machine_step, am_machine_reset, am_machine_present_start, both
 *              attaches and both detaches return AM_ERROR_INVALID_ARGUMENT and change nothing (memcmp of the whole machine object
 *              and of the whole log against copies taken immediately before the calls); (e) present_start on a deferred-schedule
 *              machine and am_bus_den_defer on a logged machine are refused; plus the argument refusals.
 *   T-NOLOG    a machine without a log has bus.pres == NULL and calls its sinks in the clock as before (mid-step; on_frame follows its
 *              on_line; the same counts and streams as the logged machine), and (d) am_machine_present_start after an am_bus_elapse that
 *              left a sample pending delivers it to the sink in the clock BEFORE the log attaches. R0526's re-entry harness and
 *              R0527's reset-storm test run unedited in ctest. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "synth_rom.h"
/* [R0555 / ADR-0085 D11: R0541's run F (releases/R0541_Denise_Core1/tests/host/cores_harness.h, rom_nasty_blit4 and rom_run_f), reproduced
 * so that this test depends on no other release's test file: a delay, then the 1024 x 64-word four-channel blit, one step of 1,170 lines] */
static void r0555_setw(asm_t *a, uint16_t reg, uint16_t v) { w16(a, 0x3D7C); w16(a, v); w16(a, reg); }
static void r0555_setl(asm_t *a, uint16_t reg, uint32_t v) { w16(a, 0x2D7C); w32(a, v); w16(a, reg); }
static void rom_run_f_1170(unsigned char *rom)
{
    asm_t a;
    rom_init(&a, rom); rom_delay(&a, 14000u);
    r0555_setw(&a, 0x0096, 0x8640); r0555_setw(&a, 0x0040, 0x0FCA); r0555_setw(&a, 0x0042, 0x0000); r0555_setw(&a, 0x0044, 0xFFFF); r0555_setw(&a, 0x0046, 0xFFFF);
    r0555_setw(&a, 0x0060, 0); r0555_setw(&a, 0x0062, 0); r0555_setw(&a, 0x0064, 0); r0555_setw(&a, 0x0066, 0);
    r0555_setl(&a, 0x0048, 0x00050000u); r0555_setl(&a, 0x004C, 0x00030000u); r0555_setl(&a, 0x0050, 0x00010000u); r0555_setl(&a, 0x0054, 0x00020000u);
    r0555_setw(&a, 0x0058, 0x0000);
    w16(&a, 0x33C0); w32(&a, 0x00030000u);
    rom_park(&a);
}

static int g_n, g_fail;
#define CHECK(c, msg) do { g_n++; if (!(c)) { g_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, (msg)); } } while (0)

#define MAXCB 2048
static am_machine_t MA, MB, MC;
static am_present_log_t LA;
static am_machine_t snap_m;
static am_present_log_t snap_log;
static unsigned char ROM[262144];
static am_den_record_t g_pool[4];

typedef struct rec {
    am_machine_t *m;
    uint64_t row_chain, smp_chain;
    uint64_t n_line, n_frame, n_sample;
    uint64_t seq, last_line_seq, frame_not_after_line, line_not_at_hpos0;
    uint64_t n_flag_rows, flag_vpos;   /* T-STAMP (unit): rows whose line->flags bit 0 is set */
    uint64_t ccks[MAXCB]; unsigned n_cb; uint64_t steps_nonuniform;
    /* T-FULL (d) */
    int check_slots; uint64_t d_lines, d_samples, slot_bad;
    am_present_log_t *log;
    /* T-SINKRESET: one battery per callback kind */
    int battery; unsigned bat_done[3]; unsigned bat_fail;
    /* T-FULL (c) */
    int hook_sync; int hook_fired; uint32_t sw_before, sw_after; uint64_t ino_before, ino_after;
} rec_t;
static rec_t RA, RB;
static void (*g_battery)(rec_t *r, int kind);

static uint64_t fnv(uint64_t h, uint64_t v) { h ^= v; h *= 1099511628211ull; return h; }
static void note_cb(rec_t *r) { if (r->n_cb < MAXCB) r->ccks[r->n_cb++] = r->m->timing.cck; }
static void on_line(void *ctx, const am_display_line_t *l)
{
    rec_t *r = (rec_t *)ctx; unsigned i;
    uint64_t h = r->row_chain;
    h = fnv(h, l->vpos); h = fnv(h, l->units); h = fnv(h, l->serial); h = fnv(h, l->frame); h = fnv(h, l->flags);
    for (i = 0; i < l->units; i++) h = fnv(h, l->colour[i]);
    r->row_chain = h; r->n_line++; r->seq++; r->last_line_seq = r->seq;
    if (l->flags & 1u) { r->n_flag_rows++; r->flag_vpos = l->vpos; }
    if (r->m->timing.hpos != 0u) r->line_not_at_hpos0++;
    note_cb(r);
    if (r->check_slots) {
        const am_pres_row_t *slot = &r->log->rows[r->log->row_r & (AM_PRES_ROWS - 1u)];
        if (r->log->row_r != (uint32_t)r->d_lines || slot->serial != l->serial || l->colour != slot->colour || l->code != NULL || l->sprites != NULL) r->slot_bad++;
        r->d_lines++;
    }
    if (r->battery && !r->bat_done[0]) { r->bat_done[0] = 1; g_battery(r, 0); }
}
static void on_frame(void *ctx)
{
    rec_t *r = (rec_t *)ctx;
    r->row_chain = fnv(r->row_chain, 0xF4A3E5ull); r->n_frame++; r->seq++;
    if (r->last_line_seq + 1u != r->seq) r->frame_not_after_line++;
    note_cb(r);
    if (r->battery && !r->bat_done[1]) { r->bat_done[1] = 1; g_battery(r, 1); }
}
static void on_sample(void *ctx, int16_t left, int16_t right)
{
    rec_t *r = (rec_t *)ctx;
    r->smp_chain = fnv(fnv(r->smp_chain, (uint16_t)left), (uint16_t)right); r->n_sample++;
    note_cb(r);
    if (r->check_slots) {
        if (r->log->smp_r != (uint32_t)r->d_samples) r->slot_bad++;
        r->d_samples++;
    }
    if (r->hook_sync && !r->hook_fired) {   /* T-FULL (c): reach the producer while the drain runs */
        r->hook_fired = 1; r->sw_before = r->log->smp_w; r->ino_before = r->log->inline_drains;
        am_bus_paula_sync(&r->m->bus);
        r->sw_after = r->log->smp_w; r->ino_after = r->log->inline_drains;
    }
    if (r->battery && !r->bat_done[2]) { r->bat_done[2] = 1; g_battery(r, 2); }
}
static am_display_sink_t DS[3]; static am_audio_sink_t AS[3];
static int setup(am_machine_t *m, rec_t *r, int idx, int with_display, int with_audio, am_present_log_t *log)
{
    memset(m, 0, sizeof *m); memset(r, 0, sizeof *r);
    r->m = m; r->log = log;
    if (am_machine_init(m) != AM_OK) return 0;
    if (am_memory_load_rom(&m->memory, ROM, (uint32_t)sizeof ROM) != AM_OK) return 0;
    if (am_machine_reset(m) != AM_OK) return 0;
    DS[idx].on_line = on_line; DS[idx].on_frame = on_frame; DS[idx].ctx = r;
    AS[idx].on_sample = on_sample; AS[idx].ctx = r;
    if (with_display && am_machine_attach_display_sink(m, &DS[idx]) != AM_OK) return 0;
    if (with_audio && am_machine_attach_audio_sink(m, &AS[idx]) != AM_OK) return 0;
    if (log && am_machine_present_start(m, log) != AM_OK) return 0;
    return 1;
}
/* one step, with the "were the callbacks of this step uniform in time" bookkeeping */
static am_status_t do_step(am_machine_t *m, rec_t *r)
{
    am_status_t st; unsigned i; int uniform = 1;
    r->n_cb = 0;
    st = am_machine_step(m);
    for (i = 0; i < r->n_cb; i++) if (r->ccks[i] != m->timing.cck) uniform = 0;
    if (!uniform) r->steps_nonuniform++;
    return st;
}
static int run_fields(am_machine_t *m, rec_t *r, uint64_t fields, uint64_t *statuses_bad)
{
    uint64_t n = 0;
    *statuses_bad = 0;
    while (m->bus.fields_closed < fields && n++ < 20000000ull) {
        if (do_step(m, r) != AM_OK) { (*statuses_bad)++; return 0; }
    }
    return m->bus.fields_closed >= fields;
}
static int same_streams(const rec_t *a, const rec_t *b)
{
    return a->row_chain == b->row_chain && a->smp_chain == b->smp_chain && a->n_line == b->n_line && a->n_frame == b->n_frame && a->n_sample == b->n_sample;
}

/* T-SINKRESET's battery, run from inside a callback of a logged machine */
static void battery(rec_t *r, int kind)
{
    am_machine_t *m = r->m;
    am_status_t st[8]; unsigned i; static const char *kn[3] = { "on_line", "on_frame", "on_sample" };
    memcpy(&snap_m, m, sizeof *m); memcpy(&snap_log, r->log, sizeof *r->log);
    st[0] = am_machine_step(m);
    st[1] = am_machine_reset(m);
    st[2] = am_machine_present_start(m, r->log);
    st[3] = am_machine_attach_display_sink(m, &DS[1]);
    st[4] = am_machine_detach_display_sink(m);
    st[5] = am_machine_attach_audio_sink(m, &AS[1]);
    st[6] = am_machine_detach_audio_sink(m);
    st[7] = am_bus_display_attach(&m->bus, NULL);
    for (i = 0; i < 8; i++) if (st[i] != AM_ERROR_INVALID_ARGUMENT) { r->bat_fail++; printf("       from %s: call %u returned %d, want AM_ERROR_INVALID_ARGUMENT\n", kn[kind], i, (int)st[i]); }
    if (memcmp(&snap_m, m, sizeof *m) != 0) { r->bat_fail++; printf("       from %s: the machine object changed\n", kn[kind]); }
    if (memcmp(&snap_log, r->log, sizeof *r->log) != 0) { r->bat_fail++; printf("       from %s: the log changed\n", kn[kind]); }
}

int main(void)
{
    uint64_t bad;
    printf("test_present_unit: R0528 / ADR-0072\n");

    /* ================= T-FULL (a): a 585-line step on a 512-row log ================= */
    printf("T-FULL (a): R0541's run F - a step of 1,170 lines - on the shipped %u-row log (R0555: was R0522's run B on 512 rows)\n", (unsigned)AM_PRES_ROWS);
    rom_run_f_1170(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA), "the logged machine is set up");
    CHECK(setup(&MB, &RB, 1, 1, 1, NULL), "the machine without a log is set up");
    CHECK(MA.bus.pres == &LA && MB.bus.pres == NULL, "bus.pres is the log, or NULL without one");
    CHECK(run_fields(&MA, &RA, 10u, &bad) && bad == 0u, "the logged machine ran ten fields with every step AM_OK (no AM_ERROR_CAPACITY)");
    CHECK(run_fields(&MB, &RB, 10u, &bad) && bad == 0u, "the machine without a log ran the same");
    printf("       %llu lines, %llu frames, %llu samples; inline drains %llu, row peak %u, sample peak %u\n", (unsigned long long)RA.n_line, (unsigned long long)RA.n_frame,
           (unsigned long long)RA.n_sample, (unsigned long long)LA.inline_drains, LA.row_peak, LA.smp_peak);
    CHECK(LA.inline_drains > 0u && LA.row_peak == AM_PRES_ROWS, "*** the 1,170-line step filled the log: it drained INLINE (counted) and the peak is the capacity");
    CHECK(same_streams(&RA, &RB) && RA.n_line > 2000u, "*** the sinks' two streams (rows with their frame markers, samples) equal the same ROM's on a machine without a log");
    CHECK(RA.steps_nonuniform == 0u || LA.inline_drains > 0u, "(the logged machine's callbacks lie at the step's end, except the inline drains)");

    /* ================= T-FULL (b): a driver that never drains ================= */
    printf("T-FULL (b): the log filled by a driver that never drains (am_bus_elapse)\n");
    rom_parked(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA) && setup(&MB, &RB, 1, 1, 1, NULL), "both machines set up");
    {
        unsigned i; int ok = 1;
        for (i = 0; i < 1200u && ok; i++) {   /* [R0555 / ADR-0085 D11: 1,200 lines to outrun the 1,024-row log; was 700 for 512] */
            ok = (am_bus_elapse(&MA.bus, 227u, &MA.memory) == AM_OK) && (am_bus_elapse(&MB.bus, 227u, &MB.memory) == AM_OK);
        }
        CHECK(ok, "1,200 lines elapsed on both with AM_OK (a full log is drained inline, never failed)");
        CHECK(LA.inline_drains > 0u && LA.row_peak == AM_PRES_ROWS, "*** no drain was called, the rows outran the 1,024-row log: inline drains happened");
        am_bus_present(&MA.bus);
        CHECK(LA.row_r == LA.row_w && LA.smp_r == LA.smp_w, "the final drain emptied the log");
        CHECK(same_streams(&RA, &RB) && RA.n_line > 600u, "*** then nothing was lost: the streams equal the machine without a log");
    }

    /* ================= T-FULL (c): still full after the drain ================= */
    printf("T-FULL (c): the producer reached from inside on_sample (am_bus_paula_sync) while the sample ring is full\n");
    CHECK(setup(&MA, &RA, 0, 0, 1, &LA), "a logged machine with an audio sink only (an unattached display sink appends no rows)");
    {
        uint64_t guard = 0; int full = 0; uint64_t before_present;
        while (guard++ < 40000000ull) {
            if (am_bus_elapse(&MA.bus, 1u, &MA.memory) != AM_OK) break;
            if (LA.smp_w - LA.smp_r == AM_PRES_SAMPLES) { full = 1; break; }
        }
        CHECK(full, "the sample ring was caught exactly full (4,096 samples waiting, no drain yet)");
        if (full) {
            CHECK(am_bus_elapse(&MA.bus, 80u, &MA.memory) == AM_OK && LA.smp_w - LA.smp_r == AM_PRES_SAMPLES, "80 more clocks: still exactly full, taps pending in Paula's open record");
            before_present = RA.n_sample;
            RA.hook_sync = 1;
            am_bus_present(&MA.bus);
            RA.hook_sync = 0;
            CHECK(RA.hook_fired, "the drain delivered a sample and the hook ran inside it");
            CHECK(RA.ino_after > RA.ino_before, "*** am_bus_paula_sync reached the producer while the drain ran: make_room tried a drain (counted) and it returned at once");
            CHECK(RA.sw_after == RA.sw_before, "*** nothing was appended to the full ring");
            CHECK(MA.chipset.den_record_overflow == 1u, "*** the machine's capacity flag (den_record_overflow) was raised: nothing dropped silently");
            CHECK(RA.n_sample - before_present == AM_PRES_SAMPLES, "the sink still received every one of the 4,096 samples the ring held");
            CHECK(LA.smp_r == LA.smp_w && LA.draining == 0u, "the drain finished and cleared its flag");
            CHECK(am_bus_elapse(&MA.bus, 1u, &MA.memory) == AM_ERROR_CAPACITY, "the flag surfaces as AM_ERROR_CAPACITY at the next clock");
        }
    }

    /* ================= T-FULL (d): the drain's slot discipline ================= */
    printf("T-FULL (d): inside a callback the log's own index names the item being delivered\n");
    rom_parked(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA), "set up");
    RA.check_slots = 1;
    CHECK(run_fields(&MA, &RA, 3u, &bad) && bad == 0u, "three fields run");
    CHECK(RA.slot_bad == 0u && RA.d_lines > 500u && RA.d_samples > 1000u, "*** row_r (smp_r) equals the delivered row's (sample's) index inside every callback, line->colour aliases the slot, code and sprites are NULL");
    printf("       %llu rows and %llu samples checked\n", (unsigned long long)RA.d_lines, (unsigned long long)RA.d_samples);

    /* ================= T-SINKRESET ================= */
    printf("T-SINKRESET: from inside each callback, the machine's entries refuse and change nothing\n");
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA), "set up");
    g_battery = battery; RA.battery = 1;
    CHECK(run_fields(&MA, &RA, 2u, &bad) && bad == 0u, "two fields ran");
    CHECK(RA.bat_done[0] && RA.bat_done[1] && RA.bat_done[2], "the battery ran from inside on_line, on_frame and on_sample");
    CHECK(RA.bat_fail == 0u, "*** step, reset, present_start, both attaches and both detaches (and the bus-level attach) returned AM_ERROR_INVALID_ARGUMENT and changed neither the machine nor the log, from all three callbacks");
    RA.battery = 0;
    CHECK(am_machine_present_start(&MA, &LA) == AM_ERROR_INVALID_ARGUMENT, "a second present_start on a logged machine is refused (outside a callback too)");
    CHECK(am_machine_present_start(NULL, &LA) == AM_ERROR_INVALID_ARGUMENT && am_machine_present_start(&MC, NULL) == AM_ERROR_INVALID_ARGUMENT, "NULL machine or log refused");
    memset(&MC, 0, sizeof MC);
    CHECK(am_machine_present_start(&MC, &LA) == AM_ERROR_NOT_INITIALIZED, "a machine not composed returns AM_ERROR_NOT_INITIALIZED");
    /* (e) the deferred schedule */
    memset(&MC, 0, sizeof MC);
    CHECK(am_machine_init(&MC) == AM_OK && am_bus_den_defer(&MC.bus, g_pool, 4u) == AM_OK && MC.bus.den_defer == 1u, "a machine on the deferred schedule");
    CHECK(am_machine_present_start(&MC, &LA) == AM_ERROR_INVALID_ARGUMENT && MC.bus.pres == NULL, "*** a log is refused on a deferred-schedule machine (R-PRES-DEFER)");
    CHECK(am_bus_den_defer(&MA.bus, g_pool, 4u) == AM_ERROR_INVALID_ARGUMENT && MA.bus.den_defer == 0u, "*** the deferred schedule is refused on a logged machine");

    /* ================= T-NOLOG ================= */
    printf("T-NOLOG: a machine without a log delivers in the clock as before\n");
    rom_run_b(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA) && setup(&MB, &RB, 1, 1, 1, NULL), "set up (logged, unlogged)");
    CHECK(run_fields(&MA, &RA, 10u, &bad) && run_fields(&MB, &RB, 10u, &bad) && bad == 0u, "ten fields each");
    CHECK(MB.bus.pres == NULL && RB.n_line > 0u && RB.n_frame > 0u && RB.n_sample > 0u, "the unlogged machine called on_line, on_frame and on_sample");
    CHECK(RB.line_not_at_hpos0 == 0u, "*** every on_line of the unlogged machine ran at the hpos-0 hook, inside the step");
    CHECK(RB.steps_nonuniform > 0u, "*** and mid-step: some step's callbacks lie before the step's end (the in-clock schedule)");
    CHECK(RB.frame_not_after_line == 0u && RA.frame_not_after_line == 0u, "on_frame immediately follows its on_line, in both");
    CHECK(same_streams(&RA, &RB), "the logged and unlogged machines' streams and counts are the same");
    CHECK(RA.steps_nonuniform <= LA.inline_drains + 1u, "the logged machine's callbacks lie at the step's end (but for the inline drains of the 585-line step)");
    /* (d) a pending sample at the start of a log */
    printf("T-NOLOG (d): am_machine_present_start delivers what Paula left pending to the sink in the clock first\n");
    rom_parked(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, NULL), "an unlogged machine with sinks");
    {
        uint64_t n0;
        CHECK(am_bus_elapse(&MA.bus, 227u * 3u + 100u, &MA.memory) == AM_OK, "elapsed three lines and 100 clocks outside a step");
        n0 = RA.n_sample;
        CHECK(am_machine_present_start(&MA, &LA) == AM_OK, "present_start accepted");
        CHECK(RA.n_sample > n0, "*** the sample Paula had pending was delivered to the sink at the start");
        CHECK(LA.smp_w == 0u && LA.row_w == 0u, "and not into the log: the log started empty");
        CHECK(run_fields(&MA, &RA, 1u, &bad) && bad == 0u && LA.row_peak > 0u, "the machine then runs on the log");
    }

    /* ================= T-STAMP (unit): the RESET flag is Denise's, set by the line a RESET instruction executed in, and only that one ================= */
    printf("T-STAMP (unit): a ROM that executes one RESET instruction: exactly one row carries the stamp bit, on both schedules\n");
    {
        asm_t a; uint64_t k;
        rom_init(&a, ROM); rom_delay(&a, 3000u); w16(&a, 0x4E70); rom_park(&a);   /* ... ; RESET ; bra.s * */
        CHECK(setup(&MA, &RA, 0, 1, 1, &LA) && setup(&MB, &RB, 1, 1, 1, NULL), "set up (logged, unlogged)");
        CHECK(run_fields(&MA, &RA, 4u, &bad) && run_fields(&MB, &RB, 4u, &bad) && bad == 0u, "four fields each");
        k = RA.n_flag_rows;
        CHECK(k == 1u && RB.n_flag_rows == 1u && RA.flag_vpos == RB.flag_vpos && RA.flag_vpos > 44u,
              "*** exactly one row has line->flags bit 0 (the line the RESET executed in), the same row on the logged and the unlogged machine; the latch is cleared at the replay's end, so the stamp does not spread to the next rows");
        printf("       the stamped row: vpos %llu; rows seen %llu\n", (unsigned long long)RA.flag_vpos, (unsigned long long)RA.n_line);
        CHECK(same_streams(&RA, &RB), "the stamp changes no row, sample or marker: the streams are the unlogged machine's");
    }
    /* ================= the reset's drain (D3 (b)) ================= */
    printf("T-NOLOG (reset): am_machine_reset drains the log at its end, as the unlogged machine's sinks had received everything by then\n");
    rom_parked(ROM);
    CHECK(setup(&MA, &RA, 0, 1, 1, &LA) && setup(&MB, &RB, 1, 1, 1, NULL), "set up (logged, unlogged)");
    {
        uint64_t before;
        CHECK(am_bus_elapse(&MA.bus, 227u * 3u + 100u, &MA.memory) == AM_OK && am_bus_elapse(&MB.bus, 227u * 3u + 100u, &MB.memory) == AM_OK, "elapsed three lines and 100 clocks on both");
        before = RA.n_sample + RA.n_line;
        CHECK(am_machine_reset(&MA) == AM_OK && am_machine_reset(&MB) == AM_OK, "both machines reset");
        CHECK(LA.row_r == LA.row_w && LA.smp_r == LA.smp_w && LA.draining == 0u, "*** the log is empty after am_machine_reset: the reset's rows and samples reached the sinks at the reset's end, outside the clock");
        CHECK(RA.n_sample + RA.n_line > before, "(the reset did deliver something: Paula's pending sample and Denise's rows)");
        CHECK(same_streams(&RA, &RB), "and the sinks' streams equal the unlogged machine's right after the reset");
    }

    printf("test_present_unit: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
