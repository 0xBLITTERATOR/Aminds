/*
 * r0555_harness.h - R0555's shared test harness (specs/denise_behind_by_the_queue.md section 2; ADR-0085 rev 5.1, RATIFIED by Francesco
 * 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a").
 *
 * R0541's cores_harness.h (the recorder, the exporter's F-line emulation, the drivers, the titles) and R0528's synth_rom.h (the assembler,
 * runs B and S, the parked loop) by include path; this file adds:
 *   - the CLX ROM (T-CLX, T-CLXSEQ): a guest that switches PF1-PF2 collisions on and off with CLXCON inside the display window and reads
 *     CLXDAT into a buffer at $40000 (pointer kept at $000F0 across resets: chip RAM survives a machine reset, am_memory_reset), with a
 *     nasty A->D blit every 8th iteration whose read waits for the bus across line ends (ADR-0085 D2.4's case) and a RESET instruction
 *     every 61st iteration;
 *   - a scripted single-thread worker (the clock hook replays inside core 0's waits; the test replays between steps by a policy): the
 *     state of a lagging Denise built deterministically (T-MARKS, T-HOLD);
 *   - drivers: the step driver (the board's read: one read a step) and the line driver (the exporter's: one read an advance, the F line
 *     closed after each advance).
 * Static storage for machines and logs; no ROM, ADF or firmware byte is written anywhere.
 */
#ifndef R0555_HARNESS_H
#define R0555_HARNESS_H

#include "cores_harness.h"
#ifdef AM_CORES
#include "aminds/am_cores.h"
#endif

/* ------------------------------------------------------------------ a small assembler on synth_rom.h's asm_t */
static inline void r5_label_bne(asm_t *a, unsigned target) { int d = (int)target - (int)(a->at + 2u); w16(a, (uint16_t)(0x6600u | ((unsigned)d & 0xFFu))); }
static inline void r5_label_bra(asm_t *a, unsigned target) { int d = (int)target - (int)(a->at + 2u); w16(a, (uint16_t)(0x6000u)); w16(a, (uint16_t)d); }
static inline void r5_setw(asm_t *a, uint16_t reg, uint16_t v) { w16(a, 0x3D7C); w16(a, v); w16(a, reg); }        /* move.w #v,reg(a6) */
static inline void r5_setl(asm_t *a, uint16_t reg, uint32_t v) { w16(a, 0x2D7C); w32(a, v); w16(a, reg); }        /* move.l #v,reg(a6) */
static inline void r5_read_clx(asm_t *a) { w16(a, 0x30EE); w16(a, 0x000E); w16(a, 0x23C8); w32(a, 0x000000F0u); }   /* move.w $0E(a6),(a0)+ ; move.l a0,($F0).l */
/* d0 = (d3 & mask) + 1; L: subq.l #1,d0; bne.s L */
static inline void r5_var_delay(asm_t *a, uint32_t mask)
{
    unsigned l;
    w16(a, 0x2003);                                        /* move.l d3,d0 */
    w16(a, 0x0280); w32(a, mask);                          /* andi.l #mask,d0 */
    w16(a, 0x5280);                                        /* addq.l #1,d0 */
    l = a->at; w16(a, 0x5380); r5_label_bne(a, l);         /* L: subq.l #1,d0 ; bne.s L */
}
static inline void r5_ovl_off(asm_t *a)
{
    w16(a, 0x13FC); w16(a, 0x0003); w32(a, 0x00BFE201u);   /* move.b #3,$BFE201 */
    w16(a, 0x13FC); w16(a, 0x0002); w32(a, 0x00BFE001u);   /* move.b #2,$BFE001: OVL off */
}
/* after a reset (the machine's, or the RESET instruction's chipset reset: CLXCON 0, DIW 0): CLXCON $0FFF first, no window yet, then two
 * reads at once, in the reset's line or the next - lines L-2 and before still hold unmerged bits produced BEFORE the reset (Denise clears
 * her accumulators only when she replays the reset's line), so the reset filter must drop them (ADR-0066 D4, Erratum E1; R0555's M10) */
static inline void r5_after_reset(asm_t *a)
{
    r5_setw(a, 0x0098, 0x0FFF);
    r5_read_clx(a); r5_read_clx(a);
}
#define R5_BUF0 0x00040000u
#define R5_BUF1 0x0007FF00u
#define R5_PTR  0x000000F0u
/* the CLX ROM (spec section 2) */
static inline void rom_clx(unsigned char *rom)
{
    asm_t a; unsigned loop, noblit, noreset, nowrap, have;
    rom_init(&a, rom);
    w16(&a, 0x2079); w32(&a, R5_PTR);                                         /* movea.l ($F0).l,a0 */
    w16(&a, 0xB1FC); w32(&a, 0u);                                             /* cmpa.l #0,a0 */
    have = a.at; w16(&a, 0x6600);                                             /* bne.s have (patched) */
    w16(&a, 0x41F9); w32(&a, R5_BUF0);                                        /* lea $40000,a0 */
    rom[have + 1u] = (unsigned char)(a.at - (have + 2u));
    r5_after_reset(&a);                                                       /* the machine reset's filter (rom_init runs after every reset) */
    r5_setw(&a, 0x008E, 0x2C81); r5_setw(&a, 0x0090, 0x2CC1);                 /* DIWSTRT, DIWSTOP: the PAL window */
    w16(&a, 0x7600);                                                          /* moveq #0,d3 */
    w16(&a, 0x783D);                                                          /* moveq #61,d4 */
    loop = a.at;
    r5_setw(&a, 0x0098, 0x0000);                                              /* CLXCON 0: PF1-PF2 on every displayed period */
    r5_var_delay(&a, 7u);
    r5_read_clx(&a);
    r5_setw(&a, 0x0098, 0x0FFF);                                              /* CLXCON $0FFF: no collision */
    r5_var_delay(&a, 15u);
    r5_read_clx(&a);
    r5_read_clx(&a);
    w16(&a, 0x2003); w16(&a, 0x0280); w32(&a, 7u);                            /* move.l d3,d0 ; andi.l #7,d0 */
    noblit = a.at; w16(&a, 0x6600);                                           /* bne.s noblit (patched) */
    r5_setw(&a, 0x0096, 0x8640);                                              /* DMACON: SET BLTPRI DMAEN BLTEN */
    r5_setw(&a, 0x0040, 0x09F0); r5_setw(&a, 0x0042, 0x0000); r5_setw(&a, 0x0044, 0xFFFF); r5_setw(&a, 0x0046, 0xFFFF);
    r5_setw(&a, 0x0064, 0x0000); r5_setw(&a, 0x0066, 0x0000);
    r5_setl(&a, 0x0050, 0x00020000u); r5_setl(&a, 0x0054, 0x00028000u);
    r5_setw(&a, 0x0058, (uint16_t)((64u << 6) | 32u));                        /* BLTSIZE: 64 x 32 words, the blit starts */
    r5_read_clx(&a);                                                          /* the read waits for the bus across line ends */
    rom[noblit + 1u] = (unsigned char)(a.at - (noblit + 2u));
    w16(&a, 0x5344);                                                          /* subq.w #1,d4 */
    noreset = a.at; w16(&a, 0x6600);                                          /* bne.s noreset (patched) */
    w16(&a, 0x783D);                                                          /* moveq #61,d4 */
    {   /* collisions ON for about two lines with no read, so that lines closed before the RESET hold unmerged bits (the filter's case) */
        unsigned l;
        r5_setw(&a, 0x0098, 0x0000);
        w16(&a, 0x203C); w32(&a, 150u);                                       /* move.l #150,d0 */
        l = a.at; w16(&a, 0x5380); r5_label_bne(&a, l);                       /* L: subq.l #1,d0 ; bne.s L */
    }
    w16(&a, 0x4E70);                                                          /* RESET */
    r5_ovl_off(&a);
    r5_after_reset(&a);                                                       /* the RESET instruction's filter */
    r5_setw(&a, 0x008E, 0x2C81); r5_setw(&a, 0x0090, 0x2CC1);                 /* the chipset's reset cleared the window */
    rom[noreset + 1u] = (unsigned char)(a.at - (noreset + 2u));
    w16(&a, 0xB1FC); w32(&a, R5_BUF1);                                        /* cmpa.l #$7FF00,a0 */
    nowrap = a.at; w16(&a, 0x6D00);                                           /* blt.s nowrap (patched) */
    w16(&a, 0x41F9); w32(&a, R5_BUF0);                                        /* lea $40000,a0 */
    rom[nowrap + 1u] = (unsigned char)(a.at - (nowrap + 2u));
    w16(&a, 0x23C8); w32(&a, R5_PTR);                                         /* move.l a0,($F0).l */
    w16(&a, 0x5283);                                                          /* addq.l #1,d3 */
    r5_label_bra(&a, loop);
}
/* the reads the guest stored so far (the buffer from $40000 to a0; T-CLX's runs stay below the wrap) */
static inline uint32_t r5_reads(const am_machine_t *m)
{
    const unsigned char *c = &m->memory.chip[R5_PTR];
    uint32_t p = ((uint32_t)c[0] << 24) | ((uint32_t)c[1] << 16) | ((uint32_t)c[2] << 8) | c[3];
    return (p >= R5_BUF0 && p <= R5_BUF1 + 16u) ? (p - R5_BUF0) / 2u : 0u;
}
static inline uint16_t r5_read_at(const am_machine_t *m, uint32_t i) { const unsigned char *c = &m->memory.chip[R5_BUF0 + 2u * i]; return (uint16_t)((c[0] << 8) | c[1]); }

#ifdef AM_CORES
/* ------------------------------------------------------------------ the scripted single-thread worker */
typedef struct {
    am_machine_t *m;
    uint64_t ticks;
    unsigned lag_lo, lag_hi;      /* between steps: replay until the lag is at most a value in [lag_lo, lag_hi] (xorshift); lag_hi 0: none */
    unsigned catch_up_lines;      /* between steps: after a step that closed at least this many lines, replay everything (0: never) */
    uint64_t rng;
    uint64_t in_wait_replays;
} r5_script_t;
static r5_script_t R5S;
static inline uint64_t r5_lag(const am_machine_t *m)
{
    uint64_t p = atomic_load_explicit(&m->cores.P.pub, memory_order_acquire), r = atomic_load_explicit(&m->denise.replayed_serial, memory_order_acquire);
    return p > r ? p - r : 0u;
}
static inline int r5_replay_one(am_machine_t *m) { return am_cores_worker_step(&m->cores) != 0u; }
/* the clock hook: inside every real core-0 wait, one record a poll */
static inline uint64_t r5_script_now(void *ctx)
{
    (void)ctx;
    R5S.ticks++;
    if (R5S.m != NULL && R5S.m->bus.wait_active != AM_CORES_W_NONE && r5_replay_one(R5S.m)) R5S.in_wait_replays++;
    return R5S.ticks;
}
static inline uint64_t r5_rand(void) { uint64_t x = R5S.rng; x ^= x << 13; x ^= x >> 7; x ^= x << 17; R5S.rng = x; return x; }
static inline void r5_script_between(am_machine_t *m, uint64_t lines_this_step)
{
    if (R5S.catch_up_lines != 0u && lines_this_step >= R5S.catch_up_lines) { (void)am_cores_worker_run(&m->cores); return; }
    if (R5S.lag_hi != 0u) {
        uint64_t target = R5S.lag_lo + r5_rand() % (uint64_t)(R5S.lag_hi - R5S.lag_lo + 1u);
        while (r5_lag(m) > target && r5_replay_one(m)) { }
    }
}
static inline int r5_script_start(am_machine_t *m, unsigned lag_lo, unsigned lag_hi, unsigned catch_up, uint64_t seed)
{
    am_cores_clock_t clk;
    memset(&R5S, 0, sizeof R5S);
    R5S.m = m; R5S.lag_lo = lag_lo; R5S.lag_hi = lag_hi; R5S.catch_up_lines = catch_up; R5S.rng = seed ? seed : 1u;
    memset(&clk, 0, sizeof clk); clk.now = r5_script_now; clk.delta = 0u; clk.delta_lock = 0u;   /* no deadline: the worker is the hook */
    return am_machine_cores_start(m, &clk) == AM_OK;
}

#endif
#ifdef AM_CORES
#define R5_STALL_NAME(m) am_cores_wait_name((m)->bus.stall.name)
#define R5_BETWEEN(d, m, n) do { if ((d)->scripted) r5_script_between((m), (n)); } while (0)
#else
#define R5_STALL_NAME(m) "-"
#define R5_BETWEEN(d, m, n) ((void)0)
#endif
/* ------------------------------------------------------------------ drivers */
typedef struct { int scripted; uint64_t steps; uint64_t max_lines; uint64_t bad; } r5_drive_t;
typedef void (*r5_at_step_t)(am_machine_t *m, uint64_t step, void *ctx);
/* the step driver: one read a step (hx_after_step), until `fields` fields closed; at_step (if any) runs before each step */
static inline int r5_run_steps(am_machine_t *m, hx_rec_t *r, uint64_t fields, r5_drive_t *d, r5_at_step_t at, void *ctx)
{
    while (m->bus.fields_closed < fields && d->steps < HX_STEP_CAP) {
        uint64_t s0 = m->bus.den_serial;
        am_status_t st;
        if (at != NULL) at(m, d->steps, ctx);
        r->step = d->steps;
        st = am_machine_step(m);
        if (st != AM_OK) { printf("  step %llu returned %d (stall: %s)\n", (unsigned long long)d->steps, (int)st, R5_STALL_NAME(m)); return 0; }
        if (m->bus.den_serial - s0 > d->max_lines) d->max_lines = m->bus.den_serial - s0;
        R5_BETWEEN(d, m, m->bus.den_serial - s0);
        hx_after_step(r);
        d->steps++;
    }
    return m->bus.fields_closed >= fields;
}
/* the line driver: one read an advance (the exporter's), the F line closed after each advance; with a line attached */
static inline int r5_run_lines(am_machine_t *m, am_line_t *line, hx_rec_t *r, uint64_t fields, r5_drive_t *d)
{
    while (m->bus.fields_closed < fields && d->steps < HX_STEP_CAP) {
        uint64_t s0 = m->bus.den_serial;
        am_status_t st;
        r->step = d->steps;
        st = am_machine_line(m, line);
        if (st != AM_OK) { printf("  line %llu returned %d (stall: %s)\n", (unsigned long long)d->steps, (int)st, R5_STALL_NAME(m)); return 0; }
        if (m->bus.den_serial - s0 > d->max_lines) d->max_lines = m->bus.den_serial - s0;
        R5_BETWEEN(d, m, m->bus.den_serial - s0);
        hx_after_step(r);
        d->steps++;
    }
    return m->bus.fields_closed >= fields;
}
/* the per-sink streams of two recorders (keep_events): the rows with their markers, and the samples, each in its own order */
static inline int r5_sink_streams_equal(const hx_rec_t *a, const hx_rec_t *b, size_t na, size_t nb)
{
    size_t i = 0, j = 0;
    for (;;) {
        while (i < na && a->ev[i].kind == HX_EV_SAMPLE) i++;
        while (j < nb && b->ev[j].kind == HX_EV_SAMPLE) j++;
        if (i >= na || j >= nb) break;
        if (a->ev[i].kind != b->ev[j].kind || a->ev[i].h != b->ev[j].h) return 0;
        i++; j++;
    }
    while (i < na && a->ev[i].kind == HX_EV_SAMPLE) i++;
    while (j < nb && b->ev[j].kind == HX_EV_SAMPLE) j++;
    if (i != na || j != nb) return 0;
    for (i = 0, j = 0;;) {
        while (i < na && a->ev[i].kind != HX_EV_SAMPLE) i++;
        while (j < nb && b->ev[j].kind != HX_EV_SAMPLE) j++;
        if (i >= na || j >= nb) break;
        if (a->ev[i].h != b->ev[j].h) return 0;
        i++; j++;
    }
    while (i < na && a->ev[i].kind != HX_EV_SAMPLE) i++;
    while (j < nb && b->ev[j].kind != HX_EV_SAMPLE) j++;
    return i == na && j == nb;
}
/* the F lines of b against a over a's length less `slack` (b may hold fewer: Denise's lag at the stop, ADR-0085 D10.2): index of the
 * first difference, -1 when equal; with_steps compares the step indices too */
static inline long r5_fl_prefix(const hx_rec_t *a, const hx_rec_t *b, size_t slack, int with_steps)
{
    size_t i, n = a->nfl > slack ? a->nfl - slack : 0u;
    if (b->nfl < n) return (long)b->nfl;
    for (i = 0; i < n; i++) {
        const hx_fline_t *x = &a->fl[i], *y = &b->fl[i];
        if (x->frame_hash != y->frame_hash || x->audio_hash != y->audio_hash || x->rows_hash != y->rows_hash ||
            x->samples != y->samples || x->lines != y->lines || (with_steps && x->step != y->step)) return (long)i;
    }
    return -1L;
}
#endif
