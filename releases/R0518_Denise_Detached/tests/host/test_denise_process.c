/*
 * test_denise_process.c - R0518's own suite (ADR-0066; specs/denise_process.md
 * section 6). Linked against the new machine; T1, T2, T3's Reference half and
 * T6's comparison run r0518_scenario_new and r0518_scenario_ref (the same
 * programme built against each library) and compare their output.
 *
 *   T1 the phase rule: Copper and 68000 colour writes give the Reference's rows
 *   T2 BPL1DAT's six words: six planes by DMA and 68000 BPL1DAT writes, rows equal
 *   T3 the collision window: not visible on its own line nor between barrier N
 *      and barrier N+1, visible after barrier N+1, dropped by a RESET between
 *   T4 machine reset: the open line's row is not delivered, the next row is
 *      904 periods, the serial continues
 *   T5 determinism: two runs and a deferred-schedule run, identical rows and
 *      barrier hashes (sprites, Copper colour writes, a RESET instruction)
 *   T6 capacity: the 257th register entry is AM_ERROR_CAPACITY, nothing
 *      dropped; a nasty blit spanning lines folds its collisions into the one
 *      boundary and CLXDAT equals the Reference's
 *   T7 the rows' frame and serial stamps, and the barriers' serials
 */
#define _POSIX_C_SOURCE 200809L
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_denise.h"
#include "aminds/am_display_sink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef R0518_SCENARIO_NEW
#error "R0518_SCENARIO_NEW must name the new-machine scenario binary"
#endif
#ifndef R0518_SCENARIO_REF
#error "R0518_SCENARIO_REF must name the Reference scenario binary"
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
        if (n + 4096 + 1 > cap) { cap = cap ? cap * 2 : 65536; buf = realloc(buf, cap); if (!buf) { pclose(p); return NULL; } }
        size_t got = fread(buf + n, 1, 4096, p);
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
static int find_hex(const char *s, const char *key, unsigned *v)
{
    const char *p = strstr(s, key);
    return p != NULL && sscanf(p + strlen(key), " %x", v) == 1;
}

/* ---- the in-process new machine ---------------------------------------- */
static am_machine_t g_a, g_b, g_c;
static am_den_record_t g_pool[64];

typedef struct { uint64_t h; unsigned long rows; uint64_t serial[4096]; uint32_t frame[4096]; uint16_t vpos[4096], units[4096]; unsigned n; } rows_t;
static rows_t g_ra, g_rb, g_rc;
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) { h ^= *b++; h *= 0x100000001b3ull; } return h; }
static void on_line(void *ctx, const am_display_line_t *l)
{
    rows_t *r = ctx;
    r->h = fnv(r->h, &l->vpos, sizeof l->vpos); r->h = fnv(r->h, &l->units, sizeof l->units);
    r->h = fnv(r->h, l->colour, (size_t)l->units * 2u); r->h = fnv(r->h, l->code, l->units); r->h = fnv(r->h, l->sprites, l->units);
    if (r->n < 4096u) { r->serial[r->n] = l->serial; r->frame[r->n] = l->frame; r->vpos[r->n] = l->vpos; r->units[r->n] = l->units; r->n++; }
    r->rows++;
}
#define HASH_N 1200
typedef struct { uint64_t h[HASH_N]; uint64_t li[HASH_N]; unsigned n; } bars_t;
static bars_t g_ba, g_bb, g_bc;
static void on_barrier(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bars_t *b = ctx; (void)f; (void)v;
    if (b->n < HASH_N) { b->h[b->n] = h; b->li[b->n] = li; b->n++; }
}

static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
/* [R0555 / ADR-0085 D2 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): collision bits enter CLXDAT at the read, so the test's read
 * is the memory dispatch's two calls - the bus's sync (lines <= den_serial - 2), then the read effect. Amended where it lives. Was: the
 * read effect alone, the merge having run at the boundary.] */
static uint16_t clx(am_machine_t *m) { uint16_t v = 0xEEEEu; am_bus_clx_read_sync(&m->bus); (void)am_chipset_custom_read_effect(&m->chipset, AM_CHIPSET_CUSTOM_CLXDAT, &v); return v; }
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    (void)am_memory_set_overlay(&m->memory, 0);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2's sort; ADR-0037 A3 C-DN13/C-DN15 and the ADR-0039 annotation N2, RATIFIED 2026-12-04; Gate 3 finding G3-F2:
     * this file is not in RE-10.2's named list): was no DIWSTRT write, the reset window (DIWSTRT = DIWSTOP = 0: HSTART 0, HSTOP 256), OPEN under the
     * old interval and CLOSED under the flip-flop (HSTART 0 never matches Denise's counter 2..455), so the sprite-sprite collisions of T3, T5's RESET case
     * and T6 (C-CX1: only inside the window) never registered. HSTART = AM_DEN_PICTURE_END_P with DIWSTOP still 0 gives the old horizontal span
     * from the picture end to 256 (the gate's clear and the HSTART match on the same position, the clear first) and the old vertical 0..255. */
    reg(m, 0x08E, (uint16_t)AM_DEN_PICTURE_END_P);
    w16(m, 0x0F00u, 0x60FEu);                  /* BRA.S * */
    w16(m, 0x0F10u, 0x4E70u); w16(m, 0x0F12u, 0x60FEu);   /* RESET ; BRA.S * */
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    m->cpu.pc = 0x0F00u;
    return 1;
}
static void sprite(am_machine_t *m, unsigned n, uint16_t pos, int arm)
{
    uint16_t b = (uint16_t)(0x140 + 8u * n);
    reg(m, (uint16_t)(b + 2u), 0u);
    if (!arm) return;
    reg(m, b, pos); reg(m, (uint16_t)(b + 6u), 0xFFFFu); reg(m, (uint16_t)(b + 4u), 0xFFFFu);
}
static int step_to_hpos(am_machine_t *m, unsigned hpos)
{
    unsigned long g = 0; uint16_t v = m->timing.vpos;
    while (m->timing.hpos < hpos && m->timing.vpos == v && g++ < 100000ul) if (am_machine_step(m) != AM_OK) return 0;
    return m->timing.vpos == v && m->timing.hpos >= hpos;
}
static int line_to_vpos(am_machine_t *m, am_line_t *l, unsigned vpos)
{
    unsigned g = 0;
    while (m->timing.vpos != vpos && g++ < 2000u) if (am_machine_line(m, l) != AM_OK) return 0;
    return m->timing.vpos == vpos;
}

/* T5's programme: a Copper list writing COLOR00/01, sprites 0 and 2 armed,
 * one bitplane, a RESET instruction at barrier 300 */
static int t5_prepare(am_machine_t *m, rows_t *r, int deferred)
{
    static const uint16_t cop[] = { 0x5041u, 0xFFFEu, 0x0182u, 0x0F00u, 0x5081u, 0xFFFEu, 0x0180u, 0x00F0u,
                                    0x60C1u, 0xFFFEu, 0x0182u, 0x000Fu, 0xFFFFu, 0xFFFEu };
    static am_display_sink_t sinks[3];
    static int k = 0;
    unsigned i; uint32_t a;
    if (!setup(m)) return 0;
    if (deferred && am_bus_den_defer(&m->bus, g_pool, 64u) != AM_OK) return 0;
    for (i = 0; i < sizeof cop / sizeof cop[0]; i++) w16(m, 0x2000u + 2u * i, cop[i]);
    for (a = 0; a < 0x3000u; a += 2u) w16(m, 0x10000u + a, (uint16_t)(a * 0x9E37u));
    reg(m, 0x0E0, 1u); reg(m, 0x0E2, 0u);
    reg(m, 0x08E, 0x2C81u); reg(m, 0x090, 0x2CC1u); reg(m, 0x092, 0x0038u); reg(m, 0x094, 0x00D0u); reg(m, 0x100, 0x1200u);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2000u); reg(m, 0x088, 0u);
    sprite(m, 0u, 0x4060u, 1); sprite(m, 2u, 0x4064u, 1);
    reg(m, 0x096, 0x8380u);
    memset(r, 0, sizeof *r); r->h = 0xcbf29ce484222325ull;
    sinks[k].on_line = on_line; sinks[k].on_frame = NULL; sinks[k].ctx = r;
    (void)am_bus_display_attach(&m->bus, &sinks[k]);
    k = (k + 1) % 3;
    return 1;
}
static int t5_run(am_machine_t *m, bars_t *b)
{
    am_line_t l;
    memset(&l, 0, sizeof l); memset(b, 0, sizeof *b);
    l.on_barrier = on_barrier; l.on_barrier_ctx = b;
    if (am_line_attach(m, &l) != AM_OK) return 0;
    while (l.barriers < 600u) {
        if (am_machine_line(m, &l) != AM_OK) { (void)am_line_detach(m, &l); return 0; }
        if (l.barriers >= 300u && m->cpu.pc >= 0x0F00u && m->cpu.pc < 0x0F04u && b->n < 310u && b->n >= 300u) m->cpu.pc = 0x0F10u;
    }
    (void)am_line_detach(m, &l);
    return 1;
}

int main(void)
{
    char *nw, *rf; size_t nn, nr;
    printf("R0518 - Denise's process\n");

    printf("T1 the phase rule: Copper and 68000 colour writes\n");
    nw = run_capture(R0518_SCENARIO_NEW, "phase", &nn); rf = run_capture(R0518_SCENARIO_REF, "phase", &nr);
    CHECK(nw && rf, "both scenario programmes ran");
    CHECK(nw && rf && count_prefix(nw, "R ") >= 700u, "the new machine delivered at least 700 rows");
    CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0, "*** every row identical to the Reference's, period by period (colour, code, sprites)");
    free(nw); free(rf);

    printf("T2 BPL1DAT's six words\n");
    nw = run_capture(R0518_SCENARIO_NEW, "bpl", &nn); rf = run_capture(R0518_SCENARIO_REF, "bpl", &nr);
    CHECK(nw && rf && count_prefix(nw, "R ") >= 700u, "both ran, at least 700 rows");
    CHECK(nw && rf && nn == nr && memcmp(nw, rf, nn) == 0, "*** six planes by DMA and 68000 BPL1DAT writes: every row identical to the Reference's");
    free(nw); free(rf);

    printf("T3 the collision window\n");
    {
        unsigned vn = 0, vr = 0; am_line_t l;
        nw = run_capture(R0518_SCENARIO_NEW, "clx", &nn); rf = run_capture(R0518_SCENARIO_REF, "clx", &nr);
        CHECK(nw && rf && find_hex(nw, "C10", &vn) && find_hex(rf, "C10", &vr), "both ran and read CLXDAT ten clocks after the collision");
        CHECK((vr & 0x0200u) != 0u, "the Reference returns bit 9 (sprites 0 and 2) on the collision's own line");
        CHECK((vn & 0x0200u) == 0u, "*** the new machine returns 0 for it on that line (Manifest v2.1 Sec 17.6)");
        free(nw); free(rf);
        /* the barriers, in process */
        if (!setup(&g_a)) return 2;
        memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
        CHECK(line_to_vpos(&g_a, &l, 0x60u) && g_a.timing.hpos < 60u, "the machine is at the start of line $60");
        sprite(&g_a, 0u, 0x6040u, 1); sprite(&g_a, 2u, 0x6040u, 1);
        (void)clx(&g_a);
        CHECK(step_to_hpos(&g_a, 100u) && (clx(&g_a) & 0x0200u) == 0u, "the read on the collision's own line misses it");
        sprite(&g_a, 0u, 0u, 0); sprite(&g_a, 2u, 0u, 0);
        CHECK(am_machine_line(&g_a, &l) == AM_OK && (clx(&g_a) & 0x0200u) == 0u, "*** a read between barrier N and barrier N+1 does not see it");
        CHECK(am_machine_line(&g_a, &l) == AM_OK && (clx(&g_a) & 0x0200u) != 0u, "*** the first read after barrier N+1 returns it");
        CHECK((clx(&g_a) & 0x0200u) == 0u, "and that read cleared it");
        (void)am_line_detach(&g_a, &l);
        /* a RESET instruction between the collision and the barrier drops it */
        if (!setup(&g_a)) return 2;
        memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
        (void)line_to_vpos(&g_a, &l, 0x60u);
        sprite(&g_a, 0u, 0x6040u, 1); sprite(&g_a, 2u, 0x6040u, 1);
        (void)clx(&g_a);
        (void)step_to_hpos(&g_a, 100u);
        g_a.cpu.pc = 0x0F10u;                  /* RESET ; BRA.S * */
        (void)step_to_hpos(&g_a, 120u);
        CHECK(g_a.timing.vpos == 0x60u, "the RESET instruction executed on the collision's line");
        (void)am_machine_line(&g_a, &l); (void)am_machine_line(&g_a, &l);
        CHECK((clx(&g_a) & 0x0200u) == 0u, "*** a RESET instruction between the collision and barrier N+1 drops it");
        (void)am_line_detach(&g_a, &l);
    }

    printf("T4 machine reset mid-line\n");
    {
        am_line_t l; uint64_t s0; unsigned i, seen = 0, before;
        if (!t5_prepare(&g_a, &g_ra, 0)) return 2;
        memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
        for (i = 0; i < 100u; i++) (void)am_machine_line(&g_a, &l);
        (void)step_to_hpos(&g_a, 100u);
        s0 = g_a.bus.den_serial; before = g_ra.n;
        CHECK(am_machine_reset(&g_a) == AM_OK, "am_machine_reset in the middle of a line");
        (void)am_memory_set_overlay(&g_a.memory, 0); g_a.cpu.pc = 0x0F00u;
        CHECK(g_a.bus.den_serial == s0 + 1u, "*** the serial continues: the next record is s0 + 1, never rewound");
        (void)am_machine_line(&g_a, &l); (void)am_machine_line(&g_a, &l);
        for (i = before; i < g_ra.n; i++) if (g_ra.serial[i] == s0) seen++;
        CHECK(seen == 0u, "*** the open line's row (serial s0) is never delivered");
        CHECK(g_ra.n > before && g_ra.serial[before] == s0 + 1u && g_ra.units[before] == 904u, "*** the next row is serial s0 + 1 and covers 904 periods");
        (void)am_line_detach(&g_a, &l);
    }

    printf("T5 determinism and the deferred schedule\n");
    CHECK(t5_prepare(&g_a, &g_ra, 0) && t5_run(&g_a, &g_ba), "run A: 600 barriers");
    CHECK(t5_prepare(&g_b, &g_rb, 0) && t5_run(&g_b, &g_bb), "run B: 600 barriers");
    CHECK(t5_prepare(&g_c, &g_rc, 1) && t5_run(&g_c, &g_bc), "run C, the deferred schedule (replays held to the boundary's wait): 600 barriers");
    CHECK(g_a.chipset.dmacon == 0u && g_c.chipset.dmacon == 0u && g_ba.n == 600u,
          "the RESET instruction ran (it cleared DMACON, which the programme set to $0380) and the machine continued");
    CHECK(g_ba.n == g_bb.n && memcmp(g_ba.h, g_bb.h, g_ba.n * sizeof g_ba.h[0]) == 0, "*** A and B: identical barrier hashes");
    CHECK(g_ra.rows == g_rb.rows && g_ra.h == g_rb.h && g_ra.rows > 500u, "*** A and B: identical rows");
    CHECK(g_ba.n == g_bc.n && memcmp(g_ba.h, g_bc.h, g_ba.n * sizeof g_ba.h[0]) == 0, "*** A and the deferred C: identical barrier hashes (the record digests and collision masks included)");
    printf("       rows: A %lu, deferred C %lu before its final wait, %u record(s) pending\n", g_ra.rows, g_rc.rows, g_c.bus.den_n_pending);
    /* the deferred schedule holds serial S+k-1 to the NEXT boundary's wait,
     * so at the end of the run the last closed record is still pending:
     * the end of the run is a wait for everything closed */
    am_bus_den_wait(&g_c.bus, ~0ull);
    CHECK(g_ra.rows == g_rc.rows && g_ra.h == g_rc.h, "*** A and the deferred C (after the end-of-run wait): identical rows");

    printf("T6 capacity, and the nasty blit's fold\n");
    {
        unsigned i; am_line_t l; unsigned vr = 0, maxk = 0, calls = 0;
        if (!setup(&g_a)) return 2;
        (void)am_bus_elapse(&g_a.bus, 300u, &g_a.memory);
        for (i = 0; i < 257u; i++) reg(&g_a, 0x180, (uint16_t)i);
        CHECK(g_a.bus.den_recs[g_a.bus.den_open].n_reg == AM_DEN_REG_CAP, "256 register entries recorded, the 257th refused");
        CHECK(am_bus_elapse(&g_a.bus, 1u, &g_a.memory) == AM_ERROR_CAPACITY, "*** and the next clock fails with AM_ERROR_CAPACITY - never a dropped entry");
        rf = run_capture(R0518_SCENARIO_REF, "nasty", &nr);
        CHECK(rf && find_hex(rf, "NASTY", &vr), "the Reference ran the nasty blit");
        if (!setup(&g_a)) return 2;
        memset(&l, 0, sizeof l); (void)am_line_attach(&g_a, &l);
        (void)line_to_vpos(&g_a, &l, 0x30u);
        sprite(&g_a, 0u, 0x3040u, 1); sprite(&g_a, 2u, 0x3040u, 1);
        reg(&g_a, 0x096, 0x8000u | 0x0400u | 0x0200u | 0x0040u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTCON0, 0x09F0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTCON1, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAMOD, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDMOD, 0u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0001u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTAPTL, 0x0000u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0002u);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTDPTL, 0x0000u);
        (void)clx(&g_a);
        (void)am_chipset_custom_write(&g_a.chipset, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((64u << 6) | 32u));
        while (calls < 64u && g_a.chipset.blt_busy) { if (am_machine_line(&g_a, &l) != AM_OK) break; calls++; if (l.lines_ended > maxk) maxk = l.lines_ended; }
        CHECK(maxk >= 2u, "a step spanned several lines while the blit held the bus");
        CHECK(rf && clx(&g_a) == (uint16_t)vr && (vr & 0x0200u) != 0u, "*** the folded collisions, merged at the read (ADR-0085 D2; was: at the boundary, read from chipset.clxdat), equal the Reference's CLXDAT");
        (void)am_line_detach(&g_a, &l);
        free(rf);
    }

    printf("T7 the stamps\n");
    {
        unsigned i, bad_s = 0, bad_f = 0, bad_b = 0;
        for (i = 1; i < g_ra.n; i++) {
            if (g_ra.serial[i] != g_ra.serial[i - 1] + 1u) bad_s++;
            if (g_ra.frame[i] != g_ra.frame[i - 1] + (g_ra.vpos[i] == 0u ? 1u : 0u)) bad_f++;
        }
        for (i = 1; i < g_ba.n; i++) if (g_ba.li[i] != g_ba.li[i - 1] + 1u) bad_b++;
        CHECK(g_ra.n > 500u && bad_s <= 2u, "*** consecutive rows carry consecutive serials (at most the RESET instruction's line missing)");
        CHECK(bad_f == 0u, "*** the frame stamp advances exactly at vpos 0");
        CHECK(g_ba.n == 600u && bad_b == 0u, "*** the barriers carry consecutive serials - the exported line index");
    }

    printf("%d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
