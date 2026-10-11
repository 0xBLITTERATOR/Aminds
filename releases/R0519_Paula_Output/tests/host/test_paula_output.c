/*
 * test_paula_output.c - R0519's own suite (ADR-0067; specs/paula_output.md
 * section 4). Linked against the new machine; T1-T4 and T7's Reference halves
 * run r0519_scenario_new and r0519_scenario_ref (the same programme built
 * against each library, R0518's pattern) and compare their output.
 *
 *   T1 the samples equal the Reference's, sample by sample (four channels,
 *      volume writes mid-line from the 68000 and the harness, a RESET
 *      instruction)
 *   T2 the field partition: per-field audio hash and count equal the
 *      Reference's, closed at the step boundary after the wrap, with taps at
 *      the wrap clock and in a wrap step's tail (a nasty blit across the wrap)
 *   T3 per-step delivery: by the end of each am_machine_step, the Reference's
 *      samples of that step
 *   T4 machine reset mid-line (the line's taps delivered, the filter zeroed)
 *      and from on_frame (the nested case)
 *   T5 determinism and the deferred schedule: barrier hashes, samples,
 *      per-boundary counts, filter state at every barrier; the sub-case of
 *      direct steps then am_bus_den_wait
 *   T6 capacity: the RESET-instruction lines, 9 and 16 entries, the 17th; the
 *      129th reset-only digest; the ring-overflow guard; the trailing
 *      reset-only digest (R-DN7)
 *   T7 the sink's attach and detach mid-line, and a run with no sink
 *   T8 re-entrancy: on_sample calling attach, detach or am_machine_reset is
 *      refused; a reset from on_frame is admitted
 */
#define _POSIX_C_SOURCE 200809L
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_denise.h"
#include "aminds/am_paula.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef R0519_SCENARIO_NEW
#error "R0519_SCENARIO_NEW must name the new-machine scenario binary"
#endif
#ifndef R0519_SCENARIO_REF
#error "R0519_SCENARIO_REF must name the Reference scenario binary"
#endif

static int g_fail = 0, g_n = 0;
#define CHECK(c, msg) do { g_n++; if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

/* ---- the scenario programmes ------------------------------------------ */
static char *run_capture(const char *bin, const char *scenario, size_t *len)
{
    char cmd[1024];
    FILE *p;
    char *buf = NULL;
    size_t cap = 0, n = 0;
    (void)snprintf(cmd, sizeof cmd, "'%s' %s", bin, scenario);
    p = popen(cmd, "r");
    if (p == NULL) return NULL;
    for (;;) {
        size_t got;
        if (n + 65536 + 1 > cap) { char *nb; cap = cap ? cap * 2 : 1u << 20; nb = realloc(buf, cap); if (!nb) { free(buf); pclose(p); return NULL; } buf = nb; }
        got = fread(buf + n, 1, 65536, p);
        n += got;
        if (got == 0) break;
    }
    buf[n] = 0;
    if (pclose(p) != 0) { free(buf); return NULL; }
    *len = n;
    return buf;
}
static unsigned count_prefix(const char *s, const char *pfx)
{
    unsigned c = 0; size_t k = strlen(pfx);
    const char *p = s;
    while (p && *p) { if (strncmp(p, pfx, k) == 0) c++; p = strchr(p, '\n'); if (p) p++; }
    return c;
}
/* the "S step l r" lines with the step index dropped: the bare sequence */
static char *samples_only(const char *s)
{
    size_t n = strlen(s);
    char *o = malloc(n + 1), *w = o;
    const char *p = s;
    if (!o) return NULL;
    while (*p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len > 2 && p[0] == 'S' && p[1] == ' ') {
            const char *q = memchr(p + 2, ' ', len - 2);
            if (q) { size_t k = len - (size_t)(q + 1 - p); memcpy(w, q + 1, k); w += k; *w++ = '\n'; }
        }
        if (!e) break;
        p = e + 1;
    }
    *w = 0;
    return o;
}
static unsigned long find_ul(const char *s, const char *key, int *ok)
{
    const char *p = strstr(s, key);
    unsigned long v = 0;
    *ok = (p != NULL && sscanf(p + strlen(key), " %lu", &v) == 1);
    return v;
}
static int find_int_after(const char *s, const char *key, int skip, int *v)
{
    const char *p = strstr(s, key);
    int i;
    if (!p) return 0;
    p += strlen(key);
    for (i = 0; i < skip; i++) { while (*p == ' ') p++; while (*p && *p != ' ' && *p != '\n') p++; }
    return sscanf(p, " %d", v) == 1;
}

/* ---- the in-process programme (the scenario's, on the new machine) ----- */
static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
static void audio_on(am_machine_t *m)
{
    static const uint16_t per[4] = { 300u, 411u, 523u, 679u };
    static const uint16_t vol[4] = { 64u, 40u, 0x007Fu, 0x0050u };
    unsigned x, i;
    for (x = 0; x < 4u; x++) {
        uint32_t lc = 0x2000u + 0x100u * x;
        for (i = 0; i < 16u; i++) w16(m, lc + 2u * i, (uint16_t)(((i * 37u + x * 91u) & 0xFFu) << 8 | ((i * 53u + x * 17u + 128u) & 0xFFu)));
        reg(m, (uint16_t)(0x0A0 + 0x10u * x), 0u); reg(m, (uint16_t)(0x0A2 + 0x10u * x), (uint16_t)lc);
        reg(m, (uint16_t)(0x0A4 + 0x10u * x), 16u); reg(m, (uint16_t)(0x0A6 + 0x10u * x), per[x]);
        reg(m, (uint16_t)(0x0A8 + 0x10u * x), vol[x]);
    }
    reg(m, 0x096, 0x820Fu);
}
static void resume(am_machine_t *m)
{
    (void)am_memory_set_overlay(&m->memory, 0);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    audio_on(m);
    w16(m, 0x1000u, 0x33C0u); w16(m, 0x1002u, 0x00DFu); w16(m, 0x1004u, 0xF0B8u); w16(m, 0x1006u, 0x5A40u); w16(m, 0x1008u, 0x60F6u);
    m->cpu.pc = 0x1000u;
}
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    w16(m, 0x0F00u, 0x60FEu);                                   /* BRA.S *                  */
    w16(m, 0x0F10u, 0x4E70u); w16(m, 0x0F12u, 0x60FEu);         /* RESET ; BRA.S *          */
    w16(m, 0x0F20u, 0x4E70u); w16(m, 0x0F22u, 0x4E70u); w16(m, 0x0F24u, 0x4E70u); w16(m, 0x0F26u, 0x4E70u);
    w16(m, 0x0F28u, 0x60FEu);                                   /* RESET x4 ; BRA.S *       */
    w16(m, 0x0F40u, 0x4E70u); w16(m, 0x0F42u, 0x4E70u); w16(m, 0x0F44u, 0x4E70u);
    w16(m, 0x0F46u, 0x60FEu);                                   /* RESET x3 ; BRA.S *       */
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    resume(m);
    return 1;
}

/* a recording sink */
#define CAP 65536u
typedef struct rec {
    int16_t l[CAP], r[CAP];
    unsigned long n;
    am_machine_t *m;
    int mode;                    /* T8: 1 attach, 2 detach, 3 reset, from on_sample */
    am_status_t st;
    int tried;
} rec_t;
static void on_sample(void *ctx, int16_t l, int16_t r)
{
    rec_t *k = ctx;
    if (k->mode != 0 && !k->tried) {
        k->tried = 1;
        if (k->mode == 1) k->st = am_bus_audio_attach(&k->m->bus, k->m->bus.audio);
        else if (k->mode == 2) k->st = am_bus_audio_detach(&k->m->bus);
        else k->st = am_machine_reset(k->m);
    }
    if (k->n < CAP) { k->l[k->n] = l; k->r[k->n] = r; }
    k->n++;
}
static int same_samples(const rec_t *a, const rec_t *b, unsigned long n)
{
    if (a->n < n || b->n < n || n > CAP) return 0;
    return memcmp(a->l, b->l, n * sizeof a->l[0]) == 0 && memcmp(a->r, b->r, n * sizeof a->r[0]) == 0;
}
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) { h ^= *b++; h *= 0x100000001b3ull; } return h; }
static uint64_t filter_hash(const am_paula_t *p)
{
    uint64_t h = 0xcbf29ce484222325ull;
    h = fnv(h, p->aud_flt_bq, sizeof p->aud_flt_bq);
    return fnv(h, p->aud_flt_op, sizeof p->aud_flt_op);
}
static int filter_zero(const am_paula_t *p)
{
    am_paula_t z;
    (void)am_paula_init(&z);
    return am_paula_state_equal(p, &z);
}

static am_machine_t g_a, g_b, g_c, g_d, g_e;
static rec_t g_ra, g_rb, g_rc, g_rd, g_re;
static am_den_record_t g_pool_c[64], g_pool_d[8];

/* ---- T5's barriers ------------------------------------------------------ */
#define BAR_N 700
typedef struct { uint64_t h[BAR_N], fh[BAR_N]; unsigned n; am_machine_t *m; unsigned long per_call[BAR_N]; unsigned calls; } bars_t;
static bars_t g_ba, g_bb, g_bc;
static void on_barrier(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bars_t *b = ctx; (void)f; (void)v; (void)li;
    if (b->n < BAR_N) { b->h[b->n] = h; b->fh[b->n] = filter_hash(&b->m->paula); b->n++; }
}
static int t5_prepare(am_machine_t *m, rec_t *r, am_audio_sink_t *sink, int deferred)
{
    if (!setup(m)) return 0;
    if (deferred && am_bus_den_defer(&m->bus, g_pool_c, 64u) != AM_OK) return 0;
    memset(r, 0, sizeof *r); r->m = m;
    sink->on_sample = on_sample; sink->ctx = r;
    return am_bus_audio_attach(&m->bus, sink) == AM_OK;
}
static int t5_run(am_machine_t *m, bars_t *b, rec_t *r)
{
    am_line_t l;
    unsigned call = 0;
    memset(&l, 0, sizeof l); memset(b, 0, sizeof *b); b->m = m;
    l.on_barrier = on_barrier; l.on_barrier_ctx = b;
    if (am_line_attach(m, &l) != AM_OK) return 0;
    while (l.barriers < 600u) {
        if (call == 300u) m->cpu.pc = 0x0F10u;           /* the RESET instruction */
        if (call == 302u) resume(m);
        if (am_machine_line(m, &l) != AM_OK) { (void)am_line_detach(m, &l); return 0; }
        if (b->calls < BAR_N) b->per_call[b->calls++] = r->n;
        call++;
    }
    (void)am_line_detach(m, &l);
    return 1;
}

/* ---- T6 helpers --------------------------------------------------------- */
/* step the idle loop to the start of a line whose first cadence clock is at
 * hpos <= 20, at hpos <= 5: four RESET instructions then start inside it */
static int to_good_line(am_machine_t *m)
{
    unsigned guard = 0;
    m->cpu.pc = 0x0F00u;
    while (guard++ < 2000u) {
        uint16_t v0 = m->timing.vpos;
        unsigned long g = 0;
        while (m->timing.vpos == v0 && g++ < 100000ul) if (am_machine_step(m) != AM_OK) return 0;
        if (m->timing.hpos <= 5u) {
            uint64_t start = m->timing.cck - m->timing.hpos;
            if ((64u - (unsigned)(start % 64u)) % 64u <= 20u) return 1;
        }
    }
    return 0;
}
static const am_den_record_t *rec_of(const am_machine_t *m, uint64_t serial)
{
    unsigned i;
    for (i = 0; i < m->bus.den_n; i++) if (m->bus.den_recs[i].serial == serial) return &m->bus.den_recs[i];
    return NULL;
}
static void count_kinds(const am_den_record_t *r, unsigned *taps, unsigned *resets)
{
    unsigned i;
    *taps = 0; *resets = 0;
    for (i = 0; r && i < r->pa_n; i++) { if (r->pa[i].kind == AM_PA_KIND_TAP) (*taps)++; else (*resets)++; }
}

/* T6 (e) and T8: a reset from on_frame */
typedef struct { am_machine_t *m; int armed; am_status_t st; int fired; } frame_ctx_t;
static void on_frame_reset(void *ctx)
{
    frame_ctx_t *f = ctx;
    if (f->armed) { f->armed = 0; f->fired = 1; f->st = am_machine_reset(f->m); }
}

int main(void)
{
    char *nw, *rf; size_t nn = 0, nr = 0;
    printf("R0519 - Paula's output\n");

    printf("T1 the samples equal the Reference's, sample by sample\n");
    nw = run_capture(R0519_SCENARIO_NEW, "steps", &nn); rf = run_capture(R0519_SCENARIO_REF, "steps", &nr);
    CHECK(nw && rf, "both scenario programmes ran");
    {
        char *sn = nw ? samples_only(nw) : NULL, *sr = rf ? samples_only(rf) : NULL;
        CHECK(nw && count_prefix(nw, "S ") >= 4000u && count_prefix(nw, "RESETINSTR ") == 1u,
              "the new machine delivered at least 4,000 samples, a RESET instruction executed mid-run");
        CHECK(sn && sr && strcmp(sn, sr) == 0,
              "*** every sample identical to the Reference's, in order: four channels, AUD1VOL written by the 68000 every few clocks (raw values past 64 and bit 6), AUD3VOL by the harness, a RESET instruction");
        free(sn); free(sr);
    }
    printf("T3 per-step delivery\n");
    CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0,
          "*** every sample delivered by the end of the same am_machine_step as in the Reference (each line carries the delivering step's index) - the board's case (ADR-0067 fact 4)");
    free(nw); free(rf);

    printf("T2 the field partition\n");
    nw = run_capture(R0519_SCENARIO_NEW, "fields", &nn); rf = run_capture(R0519_SCENARIO_REF, "fields", &nr);
    {
        int ok1 = 0, ok2 = 0;
        unsigned long wraps = nw ? find_ul(nw, "WRAPTAP", &ok1) : 0, tails = nw ? find_ul(nw, "TAILS", &ok2) : 0;
        CHECK(nw && rf && count_prefix(nw, "F ") == 70u, "both ran 70 fields");
        CHECK(ok1 && wraps >= 1u, "taps fell AT the wrap clock in at least one field");
        CHECK(ok2 && tails >= 1u, "and the wrap step ran on past the wrap with taps in its tail (a nasty blit held the bus)");
        CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0,
              "*** per-field audio hash and sample count identical to the Reference's, partitioned at the step boundary after the wrap (the exporter's partition)");
        printf("       %lu wrap-clock taps, %lu wrap steps with tail taps, %u F lines\n", wraps, tails, nw ? count_prefix(nw, "F ") : 0u);
    }
    free(nw); free(rf);

    printf("T4 machine reset mid-line, and from on_frame\n");
    nw = run_capture(R0519_SCENARIO_NEW, "reset", &nn); rf = run_capture(R0519_SCENARIO_REF, "reset", &nr);
    {
        int st1 = -1, st2 = -1;
        CHECK(nw && find_int_after(nw, "RESET ", 1, &st1) && st1 == 0 && find_int_after(nw, "NESTED", 0, &st2) && st2 == 0,
              "the mid-line reset and the reset from on_frame both returned AM_OK");
        CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0,
              "*** samples, their steps and the reset markers identical to the Reference's: the line's taps before the reset delivered before it returns, the filter restarted from zero after it, the nested reset exact");
    }
    free(nw); free(rf);
    {
        unsigned long i;
        am_audio_sink_t sink;
        if (!setup(&g_a)) return 2;
        memset(&g_ra, 0, sizeof g_ra); g_ra.m = &g_a; sink.on_sample = on_sample; sink.ctx = &g_ra;
        (void)am_bus_audio_attach(&g_a.bus, &sink);
        for (i = 0; i < 15000ul; i++) (void)am_machine_step(&g_a);
        while (g_a.timing.hpos < 150u) (void)am_machine_step(&g_a);
        CHECK(!filter_zero(&g_a.paula), "the filter carries signal before the reset");
        CHECK(am_machine_reset(&g_a) == AM_OK, "am_machine_reset in the middle of a line");
        CHECK(filter_zero(&g_a.paula), "*** the filter is zeroed after it (the RESET entry, ADR-0045 A1.D4 as amended)");
        CHECK(g_a.paula.samples_produced == g_a.bus.paula_ring_r && g_a.paula.samples_produced == g_ra.n
                  && g_a.paula.cursor.serial == g_a.bus.den_serial,
              "*** every tap of the line before the reset was produced and delivered by the time it returned; Paula's cursor is at the new open record");
        (void)am_bus_audio_detach(&g_a.bus);
    }

    printf("T5 determinism and the deferred schedule\n");
    {
        static am_audio_sink_t sa, sb, sc;
        unsigned i, fh_bad = 0;
        CHECK(t5_prepare(&g_a, &g_ra, &sa, 0) && t5_run(&g_a, &g_ba, &g_ra), "run A (host): 600 barriers");
        CHECK(t5_prepare(&g_b, &g_rb, &sb, 0) && t5_run(&g_b, &g_bb, &g_rb), "run B (host): 600 barriers");
        CHECK(t5_prepare(&g_c, &g_rc, &sc, 1) && t5_run(&g_c, &g_bc, &g_rc), "run C, the deferred schedule (Paula at the boundary, Denise at the wait): 600 barriers");
        CHECK(g_ba.n == 600u && g_bb.n == 600u && g_bc.n == 600u && g_ra.n > 2000ul, "600 barriers each, more than 2,000 samples (600 lines, three or four taps each)");
        CHECK(memcmp(g_ba.h, g_bb.h, sizeof g_ba.h) == 0, "*** A and B: identical barrier hashes (Paula's digest included)");
        CHECK(memcmp(g_ba.h, g_bc.h, sizeof g_ba.h) == 0, "*** A and the deferred C: identical barrier hashes");
        CHECK(g_ra.n == g_rb.n && g_ra.n == g_rc.n && same_samples(&g_ra, &g_rb, g_ra.n) && same_samples(&g_ra, &g_rc, g_ra.n),
              "*** A, B and C: identical samples, in order");
        CHECK(memcmp(g_ba.per_call, g_bb.per_call, sizeof g_ba.per_call) == 0 && memcmp(g_ba.per_call, g_bc.per_call, sizeof g_ba.per_call) == 0,
              "*** identical per-boundary sample counts (every tap of an am_machine_line call delivered within it, on both schedules)");
        for (i = 0; i < 600u; i++) if (g_ba.fh[i] != g_bb.fh[i] || g_ba.fh[i] != g_bc.fh[i]) fh_bad++;
        CHECK(fh_bad == 0u, "*** identical am_paula_t filter state at every barrier");
        CHECK(am_paula_state_equal(&g_a.paula, &g_c.paula) && g_a.chipset.dmacon != 0u, "and at the end (the programme resumed after its RESET instruction)");
    }
    printf("T5 sub-case: direct steps on the deferred schedule, then am_bus_den_wait\n");
    {
        static am_audio_sink_t sd, se;
        unsigned long held, i;
        unsigned open_taps, k;
        int cap_seen = 0, resident = 0;
        uint64_t start;
        if (!setup(&g_d) || !setup(&g_e)) return 2;
        CHECK(am_bus_den_defer(&g_d.bus, g_pool_d, 8u) == AM_OK, "D switches to the deferred schedule over an 8-record pool");
        memset(&g_rd, 0, sizeof g_rd); memset(&g_re, 0, sizeof g_re); g_rd.m = &g_d; g_re.m = &g_e;
        sd.on_sample = on_sample; sd.ctx = &g_rd; se.on_sample = on_sample; se.ctx = &g_re;
        (void)am_bus_audio_attach(&g_d.bus, &sd); (void)am_bus_audio_attach(&g_e.bus, &se);
        start = g_d.timing.cck;
        while (g_d.timing.cck < start + 4u * 227u + 100u) { if (am_machine_step(&g_d) != AM_OK || am_machine_step(&g_e) != AM_OK) break; }
        held = g_rd.n;
        CHECK(held == 0u && g_re.n >= 14u, "D delivered nothing during direct steps (the deferred schedule skips the step's end); E (host) delivered every tap");
        am_bus_den_wait(&g_d.bus, ~0ull);
        open_taps = 0;
        for (k = 0; k < g_d.bus.den_recs[g_d.bus.den_open].pa_n; k++) if (g_d.bus.den_recs[g_d.bus.den_open].pa[k].kind == AM_PA_KIND_TAP) open_taps++;
        CHECK(g_rd.n + open_taps == g_re.n && same_samples(&g_rd, &g_re, g_rd.n),
              "*** am_bus_den_wait delivered every closed record's samples, in order, alternating with the rows: a prefix of E's, short exactly by the open record's taps");
        CHECK(am_bus_audio_attach(&g_d.bus, g_d.bus.audio) == AM_OK && g_rd.n == g_re.n && same_samples(&g_rd, &g_re, g_re.n),
              "*** and the open prefix at the next delivery point: none lost, none twice");
        for (i = 0; i < 400000ul; i++) { am_status_t st = am_machine_step(&g_d); if (st == AM_ERROR_CAPACITY) { cap_seen = 1; break; } if (st != AM_OK) break; }
        for (k = 0; k < 8u; k++) if (g_pool_d[k].serial == g_d.paula.cursor.serial) resident = 1;
        CHECK(cap_seen && resident, "*** direct steps past the pool's depth fail with AM_ERROR_CAPACITY: no slot is reused over entries not yet processed (the record at Paula's cursor is still in the pool)");
    }

    printf("T6 capacity\n");
    {
        unsigned taps = 0, resets = 0, i;
        uint64_t s;
        am_status_t st = AM_OK;
        const am_den_record_t *r;
        /* (a) four RESET instructions in one line */
        if (!setup(&g_a)) return 2;
        CHECK(to_good_line(&g_a), "a line whose four cadence clocks all fall after its first RESET's start");
        s = g_a.bus.den_serial;
        g_a.cpu.pc = 0x0F20u;
        for (i = 0; i < 4u && st == AM_OK; i++) { st = am_machine_step(&g_a); (void)am_memory_set_overlay(&g_a.memory, 0); }
        r = rec_of(&g_a, s);
        count_kinds(r, &taps, &resets);
        CHECK(st == AM_OK && r != NULL && r->closed && resets == 4u && taps == 4u && r->pa_n == 8u,
              "*** four RESET instructions in one line: four RESET and four TAP entries, 8, recorded and run (no AM_ERROR_CAPACITY)");
        /* three RESET instructions and a machine reset in one line */
        if (!setup(&g_a)) return 2;
        (void)to_good_line(&g_a);
        s = g_a.bus.den_serial;
        g_a.cpu.pc = 0x0F40u; st = AM_OK;
        for (i = 0; i < 3u && st == AM_OK; i++) { st = am_machine_step(&g_a); (void)am_memory_set_overlay(&g_a.memory, 0); }
        {
            uint64_t start = g_a.timing.cck - g_a.timing.hpos;
            unsigned last_tap = (64u - (unsigned)(start % 64u)) % 64u + 192u;
            while (st == AM_OK && g_a.bus.den_serial == s && g_a.timing.hpos <= last_tap) st = am_machine_step(&g_a);
        }
        CHECK(st == AM_OK && g_a.bus.den_serial == s, "three RESET instructions ran and the line's fourth tap passed, still inside the line");
        CHECK(am_machine_reset(&g_a) == AM_OK, "a machine reset in that line");
        r = rec_of(&g_a, s);
        count_kinds(r, &taps, &resets);
        CHECK(r != NULL && r->reset_only && taps == 4u && resets == 4u && r->pa_n == 8u && r->pa[7].kind == AM_PA_KIND_RESET,
              "*** three RESET instructions and a machine reset in one line: 8 entries, the machine reset's last, the record reset-closed (ADR-0067's 9 is an upper bound: a fourth RESET instruction's 66 clocks carry its step past the line's end, so 8 is the reachable maximum)");
        /* (b) 9 entries run; 16 recorded; the 17th refused, never dropped */
        if (!setup(&g_a)) return 2;
        while (g_a.timing.hpos != 5u) (void)am_bus_elapse(&g_a.bus, 1u, &g_a.memory);
        {
            am_den_record_t *open = &g_a.bus.den_recs[g_a.bus.den_open];
            static const int8_t os[4] = { 0, 0, 0, 0 };
            static const uint16_t vol[4] = { 0, 0, 0, 0 };
            unsigned before = open->pa_n, ok_appends = 0;
            uint64_t ser = open->serial;
            while (open->pa_n < 9u) if (am_paula_test_append(open, AM_PA_KIND_RESET, 5u, os, vol) == AM_OK) ok_appends++; else break;
            CHECK(open->pa_n == 9u && ok_appends == 9u - before, "the open record carries 9 entries (its TAPs so far, then RESET entries through am_paula_test_append)");
            st = AM_OK;
            while (st == AM_OK && g_a.bus.den_serial == ser) st = am_bus_elapse(&g_a.bus, 1u, &g_a.memory);
            r = rec_of(&g_a, ser);
            CHECK(st == AM_OK && r && r->pa_n >= 9u && r->pa_n <= 13u && g_a.paula.cursor.serial == ser + 1u,
                  "*** 9 entries and the line's own TAPs (up to 13) close and are processed - no AM_ERROR_CAPACITY");
            open = &g_a.bus.den_recs[g_a.bus.den_open];
            ser = open->serial;
            while (open->pa_n < AM_PA_ENTRY_CAP && am_paula_test_append(open, AM_PA_KIND_RESET, 9u, os, vol) == AM_OK) {}
            CHECK(open->pa_n == 16u, "16 entries recorded in the next line");
            CHECK(am_paula_test_append(open, AM_PA_KIND_RESET, 9u, os, vol) == AM_ERROR_CAPACITY && open->pa_n == 16u,
                  "*** a seventeenth entry is AM_ERROR_CAPACITY, nothing overwritten");
            st = AM_OK;
            for (i = 0; i < 227u && st == AM_OK; i++) st = am_bus_elapse(&g_a.bus, 1u, &g_a.memory);
            CHECK(st == AM_ERROR_CAPACITY && (g_a.timing.cck % 64u) == 0u && open->pa_n == 16u && open->serial == ser,
                  "*** and the bus's own TAP into the full list fails its clock with AM_ERROR_CAPACITY - never a dropped entry (R-DN1)");
        }
        /* (c) the reset-only digest list: 64 records between two barriers run, a 65th is AM_ERROR_CAPACITY */
        {
            am_line_t l;
            int n;
            for (n = 64; n <= 65; n++) {
                int j; am_status_t lst;
                if (!setup(&g_a)) return 2;
                memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
                (void)am_machine_line(&g_a, &l);
                for (j = 0; j < n; j++) (void)am_machine_reset(&g_a);
                resume(&g_a);
                lst = am_machine_line(&g_a, &l);
                if (n == 64) CHECK(lst == AM_OK && g_a.n_reset_digests == 0u && l.barriers == 2u,
                                   "*** 64 reset-closed records between two barriers: 128 digests, all hashed at the next barrier");
                else CHECK(lst == AM_ERROR_CAPACITY && g_a.n_reset_digests == AM_MACHINE_RESET_DIGESTS && am_bus_den_closed_count(&g_a.bus) >= 2u,
                           "*** a 65th (its 129th digest) is AM_ERROR_CAPACITY from am_machine_line, the record left in the FIFO - never a truncated hash (R-DN7's second defect)");
                (void)am_line_detach(&g_a, &l);
            }
        }
        /* (d) the ring-overflow guard: a ring of 2, driven without steps */
        {
            static am_audio_sink_t sg, sh;
            unsigned long clocks = 0, caps = 0;
            if (!setup(&g_a) || !setup(&g_b)) return 2;
            CHECK(am_paula_test_shrink_ring(&g_a.paula, 2u) == AM_OK, "machine G's ring shrunk to 2 slots (test only)");
            memset(&g_ra, 0, sizeof g_ra); memset(&g_rb, 0, sizeof g_rb); g_ra.m = &g_a; g_rb.m = &g_b;
            sg.on_sample = on_sample; sg.ctx = &g_ra; sh.on_sample = on_sample; sh.ctx = &g_rb;
            (void)am_bus_audio_attach(&g_a.bus, &sg); (void)am_bus_audio_attach(&g_b.bus, &sh);
#ifdef AM_CORES
            /* R0541 (ADR-0080 D3.2 b, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; SPEC 6 (c): amended where it
             * lives, under AM_CORES ONLY): the record pool is AM_DEN_POOL = 256 records on every schedule under AM_CORES, not 2, so the slot
             * guard this run waits for needs Paula's lag to reach the whole pool; G's Paula still advances (2 samples a line against H's ~3.6),
             * so the lag grows by about 0.44 records a line and the guard came at 133,002 clocks when measured (R0541 Gate 3; the OFF run: 661).
             * The bound is the OFF bound scaled by the pool's ratio, 20,000 x 256 / 2 = 2,560,000 clocks (19 times the measured run, as 20,000
             * is 30 times the OFF one); the assertions are unchanged. */
            while (!g_a.bus.den_closed_overflow && clocks < 20000ul * (AM_DEN_POOL / 2u)) {
#else
            while (!g_a.bus.den_closed_overflow && clocks < 20000ul) {
#endif
                if (am_bus_elapse(&g_a.bus, 1u, &g_a.memory) == AM_ERROR_CAPACITY) caps++;
                (void)am_bus_elapse(&g_b.bus, 1u, &g_b.memory);
                clocks++;
            }
            (void)am_bus_audio_attach(&g_b.bus, &sh);   /* H's open prefix too */
            r = rec_of(&g_a, g_a.paula.cursor.serial);
            CHECK(g_a.paula.ring_overflow && caps >= 1u, "G's ring overflowed at a line close: the clock returned AM_ERROR_CAPACITY, Paula stopped before the entry");
            CHECK(g_a.bus.den_closed_overflow && r != NULL && !r->reset_only && g_a.paula.cursor.entry < r->pa_n,
                  "*** the run continued until the bus refused to open a slot over Paula's unfinished record: that record is still resident, its unprocessed entries intact");
            CHECK(g_ra.n > 0u && g_ra.n == g_a.bus.paula_ring_r && same_samples(&g_ra, &g_rb, g_ra.n),
                  "*** no sample dropped: everything G delivered is, in order, the head of the 8-slot machine's sequence");
            printf("       %lu clocks, %lu AM_ERROR_CAPACITY returns, %lu samples delivered of %lu\n", clocks, caps, g_ra.n, g_rb.n);
        }
        /* (e) the trailing reset-only digest (R-DN7's first defect) */
        {
            static frame_ctx_t fa, fb;
            static am_display_sink_t da, db;
            am_line_t la, lb;
            int fired = 0, prior_equal = 1;
            unsigned calls = 0;
            /* the idle loop (BRA.S *): a reset nested in a clock of a step that is
             * settling its bus-cycle debt leaves that step running on (see
             * docs/gate3_implementation_notes.md, "observed, not changed"), which
             * would close another record in the same call and hash the digests
             * there; the idle loop's steps keep the reset-closed record last */
            if (!setup(&g_a) || !setup(&g_b)) return 2;
            g_a.cpu.pc = 0x0F00u; g_b.cpu.pc = 0x0F00u;
            fa.m = &g_a; fb.m = &g_b;
            da.on_line = NULL; da.on_frame = on_frame_reset; da.ctx = &fa;
            db.on_line = NULL; db.on_frame = on_frame_reset; db.ctx = &fb;
            (void)am_bus_display_attach(&g_a.bus, &da); (void)am_bus_display_attach(&g_b.bus, &db);
            memset(&la, 0, sizeof la); memset(&lb, 0, sizeof lb);
            (void)am_line_attach(&g_a, &la);
            while (calls < 400u && !fired) {
                if (calls == 100u) { fa.armed = 1; }
                (void)am_machine_line(&g_a, &la);
                fired = fa.fired;
                calls++;
            }
            CHECK(fired && fa.st == AM_OK && la.lines_ended == 1u, "a machine reset from on_frame during am_machine_line, admitted; the call ended one line");
            CHECK(g_a.n_reset_digests == 2u, "*** its reset-closed record was popped after the call's last barrier, and its two digests persist in am_machine_t");
            (void)am_line_detach(&g_a, &la);
            /* the twin: identical, except that its trailing digests are dropped, as R0518 dropped them */
            {
                uint64_t ha[2], hb[2];
                unsigned c;
                if (!setup(&g_a) || !setup(&g_b)) return 2;
                g_a.cpu.pc = 0x0F00u; g_b.cpu.pc = 0x0F00u;
                fa.armed = 0; fa.fired = 0; fb.armed = 0; fb.fired = 0;
                (void)am_bus_display_attach(&g_a.bus, &da); (void)am_bus_display_attach(&g_b.bus, &db);
                memset(&la, 0, sizeof la); memset(&lb, 0, sizeof lb);
                (void)am_line_attach(&g_a, &la);
                for (c = 0; c < calls; c++) { if (c == 100u) fa.armed = 1; (void)am_machine_line(&g_a, &la); }
                ha[1] = la.barrier_hash;
                resume(&g_a);
                (void)am_machine_line(&g_a, &la); ha[0] = la.barrier_hash;
                (void)am_line_detach(&g_a, &la);
                (void)am_line_attach(&g_b, &lb);
                for (c = 0; c < calls; c++) { if (c == 100u) fb.armed = 1; (void)am_machine_line(&g_b, &lb); }
                hb[1] = lb.barrier_hash;
                g_b.n_reset_digests = 0u;                 /* R0518's discard */
                resume(&g_b);
                (void)am_machine_line(&g_b, &lb); hb[0] = lb.barrier_hash;
                (void)am_line_detach(&g_b, &lb);
                prior_equal = (ha[1] == hb[1]);
                CHECK(fa.fired && fb.fired && prior_equal, "the twin ran identically up to that call (equal last barrier hashes)");
                CHECK(g_a.n_reset_digests == 0u && ha[0] != hb[0],
                      "*** the next barrier hashes them: its hash differs from the twin's whose trailing digests were dropped (R0518's behaviour), and the list is empty after");
            }
        }
    }

    printf("T7 the sink's attach and detach mid-line, and a run with no sink\n");
    nw = run_capture(R0519_SCENARIO_NEW, "attach", &nn); rf = run_capture(R0519_SCENARIO_REF, "attach", &nr);
    {
        int a1 = -1, d1 = -1;
        CHECK(nw && find_int_after(nw, "ATTACH", 0, &a1) && a1 == 0 && find_int_after(nw, "DETACH", 1, &d1) && d1 == 0 && count_prefix(nw, "S ") > 1000u,
              "attach, detach mid-line and attach again mid-line all returned AM_OK; samples flowed");
        CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0,
              "*** the samples delivered - none before the first attach, those up to the detach, those after the second attach - identical to the Reference's, with their steps");
    }
    free(nw); free(rf);

    printf("T8 re-entrancy\n");
    {
        static am_audio_sink_t s8;
        static frame_ctx_t f8;
        static am_display_sink_t d8;
        int mode;
        unsigned long i;
        /* the plain run, for comparison */
        if (!setup(&g_b)) return 2;
        memset(&g_rb, 0, sizeof g_rb); g_rb.m = &g_b; s8.on_sample = on_sample; s8.ctx = &g_rb;
        (void)am_bus_audio_attach(&g_b.bus, &s8);
        for (i = 0; i < 20000ul; i++) (void)am_machine_step(&g_b);
        for (mode = 1; mode <= 3; mode++) {
            static am_audio_sink_t sm;
            static const char *what[4] = { "", "attach", "detach", "am_machine_reset" };
            char msg[256];
            if (!setup(&g_a)) return 2;
            memset(&g_ra, 0, sizeof g_ra); g_ra.m = &g_a; g_ra.mode = mode;
            sm.on_sample = on_sample; sm.ctx = &g_ra;
            (void)am_bus_audio_attach(&g_a.bus, &sm);
            for (i = 0; i < 20000ul; i++) (void)am_machine_step(&g_a);
            (void)snprintf(msg, sizeof msg, "*** on_sample calling %s gets AM_ERROR_INVALID_ARGUMENT and changes nothing: the samples equal a plain run's", what[mode]);
            CHECK(g_ra.tried && g_ra.st == AM_ERROR_INVALID_ARGUMENT && g_ra.n == g_rb.n && same_samples(&g_ra, &g_rb, g_rb.n), msg);
        }
        if (!setup(&g_a)) return 2;
        memset(&f8, 0, sizeof f8); f8.m = &g_a; f8.armed = 1;
        d8.on_line = NULL; d8.on_frame = on_frame_reset; d8.ctx = &f8;
        (void)am_bus_display_attach(&g_a.bus, &d8);
        for (i = 0; i < 40000ul && !f8.fired; i++) (void)am_machine_step(&g_a);
        CHECK(f8.fired && f8.st == AM_OK,
              "*** a reset from on_frame (during row delivery) is admitted: AM_OK");
    }

    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
