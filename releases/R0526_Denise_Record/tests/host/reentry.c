/*
 * reentry.c - R0526's T-REENTRY and T-CONT (e) (ADR-0066 Amendment A1; specs/denise_record.md Sec 7).
 * PUBLIC API ONLY, so ONE source compiles against either tree: the committed tree and the HEAD
 * archive (b0e17550), whose output is pinned in ref/reentry_head.txt by make_reentry_ref.sh. The
 * test is that the two outputs are byte-identical: the release point moved (the slot is now
 * released after on_line returns, before on_frame) and the cursor left the record, and nothing
 * the machine or a sink can observe moved.
 *
 * The programme is R0518's T5 (r26_programme: a Copper list, two armed sprites, one bitplane).
 *   A  a sink whose on_frame resets the machine at field 2 - the admitted path (ADR-0067 D3 (iv))
 *   B  a sink whose on_line resets the machine at its 400th row - NOT admitted by the text; A1.D2 (c)'s
 *      sweep found no delivery reachable through a reset; the status of that reset is printed,
 *      whatever it is, so a difference in it would show
 *   C  the TEST-ONLY continuation (am_machine_denise_continue) every 7 and every 64 clocks, on the
 *      HOST schedule (each record is replayed at its own close, so no cursor is ever another
 *      record's); the deferred schedule is not run with continuations: outside the continuation's
 *      contract (am_machine.h: "the close of the line replays the rest") and, with a pending record
 *      whose cursor a later record's continuation overwrites, S's replay would restart from its
 *      first clock where HEAD resumed from the record's own cursor (A1 Register, R-IC-OBS-X (i))
 *
 * Each scenario prints: the rows' hash and count, the barriers' chain and count (A, B), the field
 * count, the reset's status. Nothing here compares with the run without continuation (no equivalence
 * is claimed; the unit test T-CONT (a) is where a continued record equals a fresh replay).
 */
#define _POSIX_C_SOURCE 200809L
#include "r0526_common.h"

static am_machine_t g_m;

typedef struct {
    r26_rows_t rows;
    unsigned long frames, lines;
    int reset_at_frame, reset_at_line;     /* 0: never */
    int fired; am_status_t reset_st;
} scn_t;
static scn_t g_s;
typedef struct { uint64_t chain; unsigned long n; } bars_t;
static bars_t g_b;

static void on_line(void *ctx, const am_display_line_t *l)
{
    scn_t *s = ctx;
    r26_on_line(&s->rows, l);
    s->lines++;
    if (s->reset_at_line > 0 && !s->fired && s->lines == (unsigned long)s->reset_at_line) { s->fired = 1; s->reset_st = am_machine_reset(&g_m); }
}
static void on_frame(void *ctx)
{
    scn_t *s = ctx;
    s->frames++;
    s->rows.frames++;
    if (s->reset_at_frame > 0 && !s->fired && s->frames == (unsigned long)s->reset_at_frame) { s->fired = 1; s->reset_st = am_machine_reset(&g_m); }
}
static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t li, uint64_t h)
{
    bars_t *b = ctx;
    b->chain = r26_fnv(b->chain, &frame, sizeof frame); b->chain = r26_fnv(b->chain, &vpos, sizeof vpos);
    b->chain = r26_fnv(b->chain, &li, sizeof li); b->chain = r26_fnv(b->chain, &h, sizeof h);
    b->n++;
}
static void resume(am_machine_t *m)
{
    (void)am_memory_set_overlay(&m->memory, 0);
    r26_reg(m, 0x080, 0u); r26_reg(m, 0x082, 0x2000u); r26_reg(m, 0x088, 0u);
    r26_reg(m, 0x096, 0x8380u);
    m->cpu.pc = 0x0F00u;
}
static am_display_sink_t g_sink;
static int prepare(int reset_frame, int reset_line)
{
    memset(&g_s, 0, sizeof g_s); g_s.rows.h = 0xcbf29ce484222325ull;
    g_s.reset_at_frame = reset_frame; g_s.reset_at_line = reset_line; g_s.reset_st = AM_OK;
    memset(&g_b, 0, sizeof g_b); g_b.chain = 0xcbf29ce484222325ull;
    if (!r26_programme(&g_m)) return 0;
    g_sink.on_line = on_line; g_sink.on_frame = on_frame; g_sink.ctx = &g_s;
    return am_bus_display_attach(&g_m.bus, &g_sink) == AM_OK;
}
/* A and B: the line loop with barriers */
static void run_lines(const char *name, int reset_frame, int reset_line)
{
    am_line_t l;
    int resumed = 0;
    am_status_t st = AM_OK;
    if (!prepare(reset_frame, reset_line)) { printf("%s setup-failed\n", name); return; }
    memset(&l, 0, sizeof l); l.on_barrier = on_barrier; l.on_barrier_ctx = &g_b;
    if (am_line_attach(&g_m, &l) != AM_OK) { printf("%s attach-failed\n", name); return; }
    while (l.barriers < 900u) {
        st = am_machine_line(&g_m, &l);
        if (st != AM_OK) break;
        if (g_s.fired && !resumed) { resume(&g_m); resumed = 1; }
    }
    (void)am_line_detach(&g_m, &l);
    printf("%s rows=%016llx n=%lu bars=%016llx nb=%lu frames=%lu timing_frame=%lu reset_status=%d fired=%d final_status=%d\n",
           name, (unsigned long long)g_s.rows.h, g_s.rows.rows, (unsigned long long)g_b.chain, g_b.n, g_s.frames,
           (unsigned long)g_m.timing.frame, (int)g_s.reset_st, g_s.fired, (int)st);
}
/* C: the continuation, on the host schedule, bus time only */
static void run_cont(const char *name, unsigned every)
{
    unsigned long clocks = 0, calls = 0;
    am_status_t st = AM_OK;
    if (!prepare(0, 0)) { printf("%s setup-failed\n", name); return; }
    while (clocks < 227ul * 625ul && st == AM_OK) {      /* two fields of the PAL machine */
        st = am_bus_elapse(&g_m.bus, every, &g_m.memory);
        if (st != AM_OK) break;
        clocks += every;
        (void)am_machine_denise_continue(&g_m);
        calls++;
    }
    printf("%s rows=%016llx n=%lu frames=%lu timing_frame=%lu calls=%lu final_status=%d\n",
           name, (unsigned long long)g_s.rows.h, g_s.rows.rows, g_s.frames, (unsigned long)g_m.timing.frame, calls, (int)st);
}
int main(void)
{
    run_lines("A-reset-from-on_frame-at-field-2", 2, 0);
    run_lines("B-reset-from-on_line-at-row-400", 0, 400);
    run_cont("C-continuation-every-7-clocks", 7u);
    run_cont("C-continuation-every-64-clocks", 64u);
    run_lines("Z-no-reset-control", 0, 0);
    return 0;
}
