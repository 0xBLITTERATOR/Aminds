/*
 * R0580 - the right edge: Denise's display window is a flip-flop on Denise's own line counter, with the picture line's gate
 * (ADR-0037 Amendment A3, ADR-0038 A1, ADR-0039 annotation, ADR-0054 A2, ADR-0066 annotation; RATIFIED by Francesco 2026-12-04,
 * "a: ratifico (Recommended)", docs/gate2/risposte_ratifica.md; specs/right_edge.txt revision 5.1, section 7.1, T-WIN).
 *
 * ONE SOURCE BUILT SIX TIMES: against aminds_machine (test_right_edge) and, with R0580_TREE_REFERENCE, against aminds_reference
 * (test_right_edge_ref), each for B = AM_DEN_PICTURE_END_P in {15, 30, 36} (the _b30 / _b36 builds compile this file and the tree's
 * Denise translation unit with -DAM_DEN_PICTURE_END_P=30u / 36u: specs RE-3.5, 1.5 (f)). The rule must hold in both trees for each B.
 *
 *   W1   the interval equivalence (RE-2.4): HSTART in {B, B+1, 128, 129, 130, 255} x HSTOP in {256, 257, 400, 448, 449, 450, 453},
 *        every period of rows 126..137, against today's interval; W1 EXTENDED: (a) no BPL1DAT load at all, (b) the line's only load
 *        after HSTOP; sprites at every period (the probe below), so "sprites included" holds at every position, HSTART, HSTART + 1
 *        and HSTOP - 1 among them; collisions (the continuous bit) read before HSTART and after HSTOP
 *   W2   HSTOP 449, 454, 455: the last colour clocks of line v and colour clocks 0..3 of row v+1 (RE-2.3 (a))
 *   W3   HSTOP 456, 465, 511: open across the wrap; a DIWSTOP write into 256..455 closes it, read on the next line (RE-2.3 (b))
 *   W4   HSTART 0, 1, 2 and 129 (RE-2.3 (c), RE-2.6 (d))
 *   W5   register writes mid-line (RE-2.2)
 *   W6   reset: the four bytes 0, the first row closed, CLXDAT $0000 after am_machine_reset and after am_machine_init (RE-2.3 (d), RE-5.2)
 *   W7   the vertical tail and its latch (RE-3.2, RE-3.5)
 *   W8   sprites at horizontal 0, 1, 2, 454, 455 (RE-4)
 *   W9   collisions in the tail (RE-5.1) and after reset
 *   W10  the serializer across the wrap (RE-6.1)
 *   W11  rows stay Agnus lines (RE-6.2)
 *   W12  the NTSC profile smoke (RE-1.4; see W12's own note)
 *   W13  the gate (RE-2.6): (1)..(7)
 * Every assertion a mutant must fail prints "*** W<n>" so that mutate_right_edge.sh can match it.
 *
 * THE OBSERVATION. A period's window state is not stored; it is read from the published ROW. THE SPRITE PROBE: channel 0 is armed
 * once (SPR0DATA $FFFF, colour 17 = PROBE_RGB, in front of the playfield: BPLCON2 PF1P = PF2P = 4) and re-matched every eight colour
 * clocks by an SPR0POS write (horizontal h + 1 written after clock h, for h = 7, 15, ..., 223, and 227 = lores 454 after clock 226),
 * so that a sprite pixel exists at EVERY period of the probed rows; ADR-0038's merge rule shows it exactly where the window is open.
 * With no bitplane (BPU 0) a period is in window iff its colour is PROBE_RGB. Data checks (W10, W13 (2)) use BPU 1 and COLOR01.
 *
 * THE HARNESS. test_denise_playfield.c's latch-driven helpers, restated as R0551's test restated them (that file reads m->denise and
 * cannot build against the Reference): the Copper parked, every register written by am_chipset_custom_write, the machine driven one
 * colour clock at a time. A write made after the elapse that ticked clock (v, h) acts from (v, h + 1) (C-DN1; measured on this harness
 * at Gate 3: a COLOR00 write after clock 50 first colours period 204 = 4 x 51).
 *
 * FAIL-FIRST (specs section 7): on the unchanged trees AM_DEN_PICTURE_END_P is not defined; the test then takes B = 15, reports the four
 * state bytes "not present" and runs every picture check against the trees as they were. The result of that run is recorded in
 * docs/gate3_implementation_notes.txt.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); } \
        else { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); g_failures++; } \
    } while (0)

#ifdef AM_DEN_PICTURE_END_P
#define R0580_HAVE_RULE 1
#define B ((unsigned)AM_DEN_PICTURE_END_P)
#else
#define R0580_HAVE_RULE 0
#define B 15u   /* fail-first: the unchanged trees have no constant; 15 is the specification's value */
#endif

#define LINE_CCK      227u
#define LINE_PERIODS  908u
#define COPPER_PARK   0x00002800u
#define PROBE_RGB     0x0F00u   /* COLOR17: sprite 0, code 1 */
#define PF_RGB        0x00F0u   /* COLOR01 */
#define BORDER_RGB    0x0111u   /* COLOR00 */
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))
#define BPLCON2_SPR_IN_FRONT 0x0024u   /* PF1P = PF2P = 4: every sprite pair in front of both playfields */
#define REG_CLXDAT    0x00DFF00Eu

/* the vertical window of every case: lines VS..VE-1 (DIWSTRT's high byte VS; DIWSTOP's high byte has bit 7 set, so V8 = 0: VE) */
#define VS 128u
#define VE 136u
#define ROW0 120u
#define NROWS 24u

/* ------------------------------------------------------------------ *
 * THE TREE SHIM
 * ------------------------------------------------------------------ */
#ifdef R0580_TREE_REFERENCE
#define TREE_NAME "the FROZEN REFERENCE tree"
#define DSTATE(m) (&(m)->chipset)
static void den_sync(am_machine_t *m) { (void)am_chipset_denise_sync(&m->chipset); }
static am_display_line_t line_of(am_machine_t *m)
{
    am_display_line_t l;
    memset(&l, 0, sizeof(l));
    (void)am_chipset_display_line(&m->chipset, &l);
    return l;
}
static void reset_instruction(am_machine_t *m)
{
    (void)am_chipset_reset(&m->chipset);   /* the machine's (5b) clause: one am_chipset_reset, which resets Denise in this tree */
}
#else
#define TREE_NAME "the machine tree"
#define DSTATE(m) (&(m)->denise)
static void den_sync(am_machine_t *m) { (void)am_machine_denise_continue(m); }
static am_display_line_t line_of(am_machine_t *m)
{
    am_display_line_t l;
    memset(&l, 0, sizeof(l));
    (void)am_machine_last_row(m, &l);
    return l;
}
static void reset_instruction(am_machine_t *m)
{
    am_bus_den_reset_instr(&m->bus);       /* am_machine.c's (5b) clause exactly: the RESET entry at its clock, then the chipset */
    (void)am_chipset_reset(&m->chipset);
}
#endif

/* the four bytes, or "not present" on the unchanged trees */
typedef struct { int present; unsigned hdiw, vlast, vprev, pgate; } st4_t;
static st4_t state_of(am_machine_t *m)
{
    st4_t s;
    memset(&s, 0, sizeof(s));
    den_sync(m);
#if R0580_HAVE_RULE
    s.present = 1;
    s.hdiw = DSTATE(m)->den_hdiw; s.vlast = DSTATE(m)->den_vlast; s.vprev = DSTATE(m)->den_vprev; s.pgate = DSTATE(m)->den_pgate;
#else
    (void)m;
#endif
    return s;
}

/* ------------------------------------------------------------------ *
 * THE HARNESS
 * ------------------------------------------------------------------ */
static am_machine_t g_m;

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value) { (void)am_chipset_custom_write(&m->chipset, sel, value); }
static void put(am_machine_t *m, uint32_t address, uint16_t value) { (void)am_memory_storage_write16(&m->memory, address, value); }
static int elapse(am_machine_t *m, uint32_t cck) { return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK; }
static uint16_t clx_read(am_machine_t *m)
{
    uint16_t value = 0xEEEEu;
#ifdef R0580_TREE_REFERENCE
    (void)am_chipset_denise_sync(&m->chipset);
#endif
    if (am_memory_read16(&m->memory, REG_CLXDAT, &value) != AM_OK) return 0xEEEEu;
    return value;
}

static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static uint16_t diwstrt(unsigned hstart) { return (uint16_t)((VS << 8) | (hstart & 0xFFu)); }
static uint16_t diwstop(unsigned hstop)  { return (uint16_t)((VE << 8) | ((hstop - 256u) & 0xFFu)); }

/* a sprite channel at lores position x (0..511): SPRxPOS bits 7-0 = x >> 1, SPRxCTL bit 0 = x & 1; armed by the DATA write (node0040) */
static void sprite_at(am_machine_t *m, unsigned n, unsigned x, uint16_t data)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n), (uint16_t)((x >> 1) & 0xFFu));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0CTL + 4u * n), (uint16_t)(x & 1u));   /* disarms */
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0DATB + 4u * n), 0x0000u);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0DATA + 4u * n), data);              /* arms */
}

/* the stage: composed, the Copper parked, the colours, the window, BPLCON0, a sprite-in-front priority; then one line */
static int stage(am_machine_t *m, unsigned hstart, unsigned hstop, unsigned bpu)
{
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) return 0;
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_COLOR00, BORDER_RGB);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 1u), PF_RGB);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 17u), PROBE_RGB);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 21u), 0x000Fu);   /* sprite 2's colour (W13) */
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 25u), 0x0FF0u);   /* sprite 4's colour (W13) */
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_SPR_IN_FRONT);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, diwstrt(hstart));
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, diwstop(hstop));
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(bpu));
    return elapse(m, 1u);
}

/* ------------------------------------------------------------------ *
 * THE SCENARIO RUNNER: writes and actions keyed by the clock after whose tick they happen
 * ------------------------------------------------------------------ */
enum { ACT_CLX = 250u, ACT_STATE = 251u, ACT_RESET = 252u, ACT_SPRITE = 253u };
typedef struct { uint16_t v, h; uint8_t sel; uint16_t val; uint16_t aux; } wr_t;   /* ACT_SPRITE: val = position, aux = channel */

static uint16_t g_col[NROWS][LINE_PERIODS];
static uint8_t  g_cod[NROWS][LINE_PERIODS];
static uint8_t  g_spr[NROWS][LINE_PERIODS];
static uint16_t g_units[NROWS], g_vpos[NROWS];
static int      g_have[NROWS];
static uint16_t g_clx[16];
static unsigned g_nclx;
static st4_t    g_st[16];
static unsigned g_nst;
static unsigned g_skip_bad;   /* harness: a scheduled write or probe clock jumped over (a CPU read of CLXDAT costs bus time) */

/* probe: 0 none, else the probe runs on rows [ROW0 + 1, ROW0 + NROWS - 2] (re-armed from the row before): sprite 0, 16 lores wide, re-pointed
 * after clock 0 to lores 2, after every clock h = 7 mod 8 (h <= 223) to lores 2 (h + 1), and after clock 226 to lores 454 (the next row's
 * colour clock 0 under RE-4.1): every period of the row is covered under either rule, the base's included (W1 is a regression guard there) */
static int run(am_machine_t *m, const wr_t *w, unsigned nw, int probe)
{
    unsigned last_v, i;

    memset(g_have, 0, sizeof(g_have));
    g_nclx = 0u; g_nst = 0u;
    if (probe) sprite_at(m, 0u, 0u, 0xFFFFu);   /* armed; never matches at 0 (c is 2..455), re-pointed by the probe writes */
    /* to clock (ROW0 - 1, 226) in one call */
    {
        uint32_t now = (uint32_t)m->timing.vpos * LINE_CCK + m->timing.hpos;
        uint32_t to = (ROW0 - 1u) * LINE_CCK + (LINE_CCK - 1u);
        if (to > now && !elapse(m, to - now)) return 0;
    }
    last_v = m->timing.vpos;
    g_skip_bad = 0u;
    while (m->timing.vpos < ROW0 + NROWS) {
        unsigned v, h;
        uint32_t before = (uint32_t)m->timing.vpos * LINE_CCK + m->timing.hpos, after, t;
        if (!elapse(m, 1u)) return 0;
        v = m->timing.vpos; h = m->timing.hpos;
        after = (uint32_t)v * LINE_CCK + h;
        for (t = before + 1u; t < after; t++) {   /* clocks the elapse ran without returning: nothing may be scheduled there */
            unsigned tv = t / LINE_CCK, th = t % LINE_CCK;
            for (i = 0u; i < nw; i++) if (w[i].v == tv && w[i].h == th) g_skip_bad++;
            if (probe && tv >= ROW0 && tv <= ROW0 + NROWS - 2u && ((th % 8u == 7u && th <= 223u) || th == 0u || th == LINE_CCK - 1u)) g_skip_bad++;
        }
        if (v != last_v) {
            am_display_line_t l = line_of(m);
            if (l.vpos >= ROW0 && l.vpos < ROW0 + NROWS) {
                unsigned r = l.vpos - ROW0, k;
                g_have[r] = 1; g_units[r] = l.units; g_vpos[r] = l.vpos;
                for (k = 0u; k < LINE_PERIODS; k++) {
                    g_col[r][k] = (k < l.units) ? l.colour[k] : 0xFFFFu;
                    g_cod[r][k] = (k < l.units) ? l.code[k] : 0xFFu;
                    g_spr[r][k] = (k < l.units) ? l.sprites[k] : 0xFFu;
                }
            }
            last_v = v;
        }
        for (i = 0u; i < nw; i++) {
            if (w[i].v != v || w[i].h != h) continue;
            if (w[i].sel == ACT_CLX) { if (g_nclx < 16u) g_clx[g_nclx++] = clx_read(m); }
            else if (w[i].sel == ACT_STATE) { if (g_nst < 16u) g_st[g_nst++] = state_of(m); }
            else if (w[i].sel == ACT_RESET) reset_instruction(m);
            else if (w[i].sel == ACT_SPRITE) sprite_at(m, w[i].aux, w[i].val, 0xFFFFu);
            else chip_write(m, w[i].sel, w[i].val);
        }
        if (probe && v >= ROW0 && v <= ROW0 + NROWS - 2u) {
            if (h % 8u == 7u && h <= 223u) chip_write(m, AM_CHIPSET_CUSTOM_SPR0POS, (uint16_t)(h + 1u));
            else if (h == 0u) chip_write(m, AM_CHIPSET_CUSTOM_SPR0POS, 1u);   /* lores 2: p 2..17 under either rule (the base never matches 454) */
            else if (h == LINE_CCK - 1u) chip_write(m, AM_CHIPSET_CUSTOM_SPR0POS, (uint16_t)LINE_CCK);   /* lores 454: the next row's clock 0 */
        }
    }
    if (g_skip_bad) printf("  *** HARNESS: %u scheduled clocks were jumped over\n", g_skip_bad);
    return g_skip_bad == 0u;
}

static int row_ok(unsigned v) { return v >= ROW0 && v < ROW0 + NROWS && g_have[v - ROW0] && g_units[v - ROW0] == LINE_PERIODS; }
static int inwin(unsigned v, unsigned k) { return g_col[v - ROW0][k] == PROBE_RGB; }

/* compares the probed rows [v0, v1] with an expected window function; prints the first mismatch with its tag; returns 1 if equal */
typedef int (*expect_fn)(unsigned v, unsigned k, const void *ctx);
static int compare_rows(const char *tag, const char *what, unsigned v0, unsigned v1, expect_fn f, const void *ctx)
{
    unsigned v, k, bad = 0u;
    char first[200] = "";
    for (v = v0; v <= v1; v++) {
        if (!row_ok(v)) { if (!bad) snprintf(first, sizeof(first), "row %u missing or units %u", v, (v >= ROW0 && v < ROW0 + NROWS) ? g_units[v - ROW0] : 0u); bad++; continue; }
        for (k = 0u; k < LINE_PERIODS; k++) {
            int e = f(v, k, ctx), o = inwin(v, k);
            if (e != o) {
                if (!bad) snprintf(first, sizeof(first), "row %u period %u (p %u): observed %s, expected %s (colour %03x)", v, k, k >> 1,
                                   o ? "IN" : "out", e ? "IN" : "out", g_col[v - ROW0][k]);
                bad++;
            }
        }
    }
    if (bad) printf("  *** %s %s: %u periods differ; first: %s\n", tag, what, bad, first);
    return bad == 0u;
}

static int vopen(unsigned v) { return v >= VS && v < VE; }

/* ------------------------------------------------------------------ *
 * W1 - the interval equivalence, and its extension
 * ------------------------------------------------------------------ */
typedef struct { unsigned hstart, hstop; } iv_ctx_t;
static int exp_interval(unsigned v, unsigned k, const void *c)
{
    const iv_ctx_t *x = (const iv_ctx_t *)c;
    unsigned p = k >> 1;
    return vopen(v) && p >= x->hstart && p < x->hstop;
}

static void test_w1(void)
{
    static const unsigned hs[6] = { B, B + 1u, 128u, 129u, 130u, 255u };
    static const unsigned he[7] = { 256u, 257u, 400u, 448u, 449u, 450u, 453u };
    unsigned i, j, ext, ok = 0u, all = 0u, clx_ok = 0u;
    /* CLXDAT bits (node0157's table): 1..4 odd planes to sprites 0/1, 2/3, 4/5, 6/7; 5..8 even planes to the same; 9 0-2, 10 0-4, 11 0-6 (sprite to sprite) */

    printf("W1: the interval equivalence for HSTART in [B, 255], HSTOP <= 453 (B = %u), every period of rows %u..%u, sprites at every period\n", B, ROW0 + 2u, ROW0 + NROWS - 3u);
    for (ext = 0u; ext < 2u; ext++) {
        for (i = 0u; i < 6u; i++) {
            for (j = 0u; j < 7u; j++) {
                iv_ctx_t c = { hs[i], he[j] };
                wr_t w[NROWS + 4u];
                unsigned nw = 0u, v, good;
                char what[120];
                if (!stage(&g_m, hs[i], he[j], 0u)) { all++; continue; }
                /* (b): the line's only load after HSTOP (the clock after HSTOP's position, or the line's last when HSTOP is at its end) */
                if (ext == 1u) for (v = ROW0; v < ROW0 + NROWS - 1u; v++) {
                    unsigned h = he[j] / 2u + 1u;
                    w[nw].v = (uint16_t)v; w[nw].h = (uint16_t)(h > 226u ? 226u : h); w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0xFFFFu; w[nw].aux = 0u; nw++;
                }
                /* collisions, CLXCON = 0 (every plane disabled, so every plane "matches"): sprite 2 wholly left of HSTART (when HSTART >= 18),
                 * sprite 4 at HSTOP (wholly out: [HSTOP, HSTOP + 16) and on into the next row's closed positions), sprite 6 at HSTOP - 1 (one
                 * in-window pixel). Read at line 125 (clear) and 137 (the sum; on the machine tree a read merges up to two lines back, ADR-0085 D2,
                 * so both reads are outside the window lines by two). Clocks 96: a read costs bus time, and 96..99 hold no probe write. */
                w[nw].v = 125u; w[nw].h = 96u; w[nw].sel = ACT_CLX; w[nw].val = 0u; w[nw].aux = 0u; nw++;
                w[nw].v = 137u; w[nw].h = 96u; w[nw].sel = ACT_CLX; w[nw].val = 0u; w[nw].aux = 0u; nw++;
                if (hs[i] >= 18u) sprite_at(&g_m, 2u, hs[i] - 16u, 0xFFFFu);
                sprite_at(&g_m, 4u, he[j], 0xFFFFu);
                sprite_at(&g_m, 6u, he[j] - 1u, 0xFFFFu);
                if (!run(&g_m, w, nw, 1)) { all++; continue; }
                snprintf(what, sizeof(what), "%s HSTART %u HSTOP %u", ext ? "(b) the load after HSTOP" : "(a) no load", hs[i], he[j]);
                good = (unsigned)compare_rows("W1", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_interval, &c);
                ok += good; all++;
                /* want: sprites 0/1 (the probe) and 6/7 registered against the planes (bits 1 and 4), 0 against 6 (bit 11); NOT sprite 2 left of
                 * HSTART (bits 2, 6, 9), NOT sprite 4 at HSTOP (bits 3, 7, 10) */
                if (g_nclx == 2u && (g_clx[1] & 0x0012u) == 0x0012u && (g_clx[1] & 0x0800u) != 0u && (g_clx[1] & 0x06CCu) == 0u) clx_ok++;
                else printf("  *** W1 %s: CLXDAT %04x (want bits 1, 4, 11 set; 2, 3, 6, 7, 9, 10 clear)\n", what, g_nclx == 2u ? g_clx[1] : 0xEEEEu);
            }
        }
    }
    CHECK(ok == all && all == 84u, "*** W1 every period of every probed row equals today's interval, for the 42 windows, (a) with no load and (b) with the load after HSTOP: %u of %u (B = %u)", ok, all, B);
    CHECK(clx_ok == 84u, "*** W1 collisions: a sprite wholly left of HSTART and one at HSTOP register nothing, one at HSTOP - 1 registers (C-CX1, the window's): %u of 84", clx_ok);
}

/* ------------------------------------------------------------------ *
 * W2 - HSTOP 449, 454, 455 at the wrap
 * ------------------------------------------------------------------ */
typedef struct { unsigned hstart, hstop; } w2_ctx_t;
static int exp_w2(unsigned v, unsigned k, const void *cx)
{
    const w2_ctx_t *x = (const w2_ctx_t *)cx;
    unsigned p = k >> 1;
    if (k < 4u) {                                   /* hpos 0: c = 454, 454, 455, 455 - line v-1's last positions */
        unsigned c = 454u + (k >> 1);
        return vopen(v - 1u) && c < x->hstop && x->hstop > 453u;
    }
    if (p < B) return 0;                            /* the tail beyond hpos 0: the flip-flop is clear (HSTOP matched at 449/454/455) */
    return vopen(v) && p >= x->hstart && p < x->hstop;
}
static void test_w2(void)
{
    static const unsigned he[3] = { 449u, 454u, 455u };
    unsigned j;
    printf("W2: HSTOP 449, 454, 455 - the line's last colour clocks and row v+1's colour clocks 0..3\n");
    for (j = 0u; j < 3u; j++) {
        w2_ctx_t c = { 129u, he[j] };
        char what[64];
        int ok;
        snprintf(what, sizeof(what), "HSTOP %u", he[j]);
        ok = stage(&g_m, 129u, he[j], 0u) && run(&g_m, NULL, 0u, 1) && compare_rows("W2", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_w2, &c);
        CHECK(ok, "*** W2 HSTOP %u: row v+1's periods 0..3 %s; every other period as the flip-flop gives", he[j],
              he[j] == 449u ? "closed (cleared at 449 on line v)" : he[j] == 454u ? "closed (cleared at c = 454, period 0)"
                                                                       : "IN at 0..1 (c = 454) and closed at 2..3 (cleared at c = 455)");
        if (ok && he[j] == 455u) {
            CHECK(inwin(VE, 0u) && inwin(VE, 1u) && !inwin(VE, 2u) && !inwin(VE, 3u) && !inwin(VS, 0u) && inwin(VE - 1u, 907u),
                  "*** W2 HSTOP 455 exactly: row %u (after the last window line) periods 0,1 IN and 2,3 out; row %u (the first) period 0 out; line %u's period 907 IN", VE, VS, VE - 1u);
        }
    }
}

/* ------------------------------------------------------------------ *
 * W3 - HSTOP 456, 465, 511: open across the wrap; a DIWSTOP write closes it
 * ------------------------------------------------------------------ */
typedef struct { unsigned hstart; int close_v; unsigned close_hstop; } w3_ctx_t;
static int exp_w3(unsigned v, unsigned k, const void *cx)
{
    const w3_ctx_t *x = (const w3_ctx_t *)cx;
    unsigned p = k >> 1;
    int closed_before = x->close_v >= 0 && (int)v > x->close_v;    /* line close_v cleared the flip-flop at close_hstop */
    if (p < B) {        /* line v-1's tail (c 454, 455 at periods 0..3, then p < B): its flip-flop and gate; closed if line v-1 met HSTOP 449 */
        (void)k;
        return vopen(v - 1u) && !(x->close_v >= 0 && (int)v - 1 >= x->close_v);
    }
    if (!vopen(v)) return 0;
    if (p < x->hstart) return 0;                                      /* [B, HSTART): the gate is closed (no load) */
    if (x->close_v >= 0 && (int)v >= x->close_v && p >= x->close_hstop) return 0;
    (void)closed_before;
    return 1;
}
static void test_w3(void)
{
    static const unsigned he[3] = { 456u, 465u, 511u };
    unsigned j;
    printf("W3: HSTOP 456, 465, 511 - the window stays open across the wrap; a DIWSTOP write into 256..455 closes it\n");
    for (j = 0u; j < 3u; j++) {
        w3_ctx_t c = { 129u, -1, 0u };
        char what[64];
        int ok;
        snprintf(what, sizeof(what), "HSTOP %u held", he[j]);
        ok = stage(&g_m, 129u, he[j], 0u) && run(&g_m, NULL, 0u, 1) && compare_rows("W3", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_w3, &c);
        CHECK(ok, "*** W3 HSTOP %u: open from HSTART through p 453 and row v+1's hpos 0 (c 454, 455) and tail (p < B), then closed on [B, HSTART) (no load), on every line; the last window line's tail open", he[j]);
    }
    {   /* the close: on line 131, after clock 100, DIWSTOP's low byte becomes $C1 (HSTOP 449, ahead of the beam): cleared at 449 on 131 */
        w3_ctx_t c = { 129u, 131, 449u };
        wr_t w[2];
        st4_t s;
        int ok;
        w[0].v = 131u; w[0].h = 100u; w[0].sel = AM_CHIPSET_CUSTOM_DIWSTOP; w[0].val = diwstop(449u); w[0].aux = 0u;
        w[1].v = 132u; w[1].h = 3u; w[1].sel = ACT_STATE; w[1].val = 0u; w[1].aux = 0u;
        ok = stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 2u, 1) && compare_rows("W3", "HSTOP 465 then 449 on line 131", ROW0 + 2u, ROW0 + NROWS - 3u, exp_w3, &c);
        CHECK(ok, "*** W3 a DIWSTOP write on line 131 bringing HSTOP to 449 closes the window at 449 on that line; row 132's tail is closed");
        s = g_st[0];
        CHECK(!s.present || (g_nst == 1u && s.hdiw == 0u), "*** W3 the machine on the next line (132, clock 3): den_hdiw = 0 (%s)", s.present ? "read" : "state not present");
    }
}

/* ------------------------------------------------------------------ *
 * W4 - HSTART 0, 1, 2 and 129
 * ------------------------------------------------------------------ */
typedef struct { unsigned hstart, hstop; unsigned load_v, load_h; } w4_ctx_t;
static int exp_w4(unsigned v, unsigned k, const void *cx)
{
    const w4_ctx_t *x = (const w4_ctx_t *)cx;
    unsigned p = k >> 1;
    if (x->hstart < 2u) return 0;                      /* never matches: the window never opens */
    if (k < 4u) return 0;                              /* c 454/455: the flip-flop was cleared at HSTOP 449 on the line before */
    if (p < B) return vopen(v - 1u) && p >= x->hstart; /* the HSTART match opens flip-flop and gate before the picture line's start */
    if (!vopen(v) || p >= x->hstop) return 0;
    if (x->hstart >= B) return p >= x->hstart;
    return v == x->load_v && k >= 4u * x->load_h;      /* RE-2.6 (d): from B on only after the line's first load */
}
static void test_w4(void)
{
    static const unsigned hs[4] = { 0u, 1u, 2u, 129u };
    unsigned i;
    printf("W4: HSTART 0, 1 never open a closed window; 2 sets the flip-flop at hpos 1, q 0 and waits for the first load from B on; 129 the standard screen\n");
    for (i = 0u; i < 4u; i++) {
        w4_ctx_t c = { hs[i], 449u, 130u, 41u };
        wr_t w[1];
        char what[48];
        int ok;
        w[0].v = 130u; w[0].h = 40u; w[0].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[0].val = 0x0000u; w[0].aux = 0u;   /* acts from hpos 41 */
        snprintf(what, sizeof(what), "HSTART %u", hs[i]);
        ok = stage(&g_m, hs[i], 449u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W4", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_w4, &c);
        CHECK(ok, "*** W4 HSTART %u: %s", hs[i], hs[i] < 2u ? "never opens a closed window" : hs[i] == 2u ?
              "in from period 4 (hpos 1, q 0) to B on lines whose predecessor is open, then out until the line's first load (line 130's, hpos 41) and in from it to HSTOP"
              : "today's interval");
    }
}

/* ------------------------------------------------------------------ *
 * W5 - register writes mid-line
 * ------------------------------------------------------------------ */
typedef struct { int kind; } w5_ctx_t;
static int exp_w5(unsigned v, unsigned k, const void *cx)
{
    const w5_ctx_t *x = (const w5_ctx_t *)cx;
    unsigned p = k >> 1;
    if (x->kind == 0) {          /* HSTOP 449 -> 384 on line 130 from p 402: no close on 130; held across the wrap; 131 closes at 384 */
        if (p < B) return v == 131u;                          /* line 130's tail (row 131): its flip-flop held, its gate open (HSTART) */
        if (!vopen(v)) return 0;
        if (v < 130u) return p >= 129u && p < 449u;
        if (v == 130u) return p >= 129u;                      /* to the line's end, and c 454, 455 in row 131 (p < B above) */
        return p >= 129u && p < 384u;                         /* 131: held, the gate closed on [B, 129), 384 matches; 132 on: fresh */
    }
    /* kind 1: HSTOP 449 -> 420 on line 132 from p 302 (ahead of the beam): closes at 420 */
    if (p < B || !vopen(v)) return 0;
    if (v >= 132u) return p >= 129u && p < 420u;
    return p >= 129u && p < 449u;
}
static void test_w5(void)
{
    wr_t w[1];
    w5_ctx_t c;
    unsigned k, bad = 0u;
    printf("W5: register writes mid-line act on the next match (C-DN1, RE-2.2)\n");
    /* (a) HSTOP moved behind the beam does not close */
    c.kind = 0; w[0].v = 130u; w[0].h = 200u; w[0].sel = AM_CHIPSET_CUSTOM_DIWSTOP; w[0].val = diwstop(384u); w[0].aux = 0u;
    CHECK(stage(&g_m, 129u, 449u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W5", "(a) HSTOP 449 -> 384 behind the beam", ROW0 + 2u, ROW0 + NROWS - 3u, exp_w5, &c),
          "*** W5 (a) HSTOP moved behind the beam (to 384 from p 402) does not close line 130: open to the wrap and through row 131's tail; line 131 closes at 384");
    /* (b) HSTOP moved ahead closes at the new value */
    c.kind = 1; w[0].v = 132u; w[0].h = 150u; w[0].val = diwstop(420u);
    CHECK(stage(&g_m, 129u, 449u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W5", "(b) HSTOP 449 -> 420 ahead", ROW0 + 2u, ROW0 + NROWS - 3u, exp_w5, &c),
          "*** W5 (b) HSTOP moved ahead of the beam (to 420 from p 302) closes line 132 at 420");
    /* (c) HSTART moved behind the beam (129 -> 100 from p 112: the beam passed 100, not yet 129): no match on line 132; 133 opens at 100 */
    w[0].v = 132u; w[0].h = 55u; w[0].sel = AM_CHIPSET_CUSTOM_DIWSTRT; w[0].val = diwstrt(100u);
    if (!(stage(&g_m, 129u, 449u, 0u) && run(&g_m, w, 1u, 1) && row_ok(132u) && row_ok(133u))) bad++;
    else {
        for (k = 0u; k < LINE_PERIODS; k++) if (inwin(132u, k)) bad++;
        for (k = 0u; k < LINE_PERIODS; k++) if (inwin(133u, k) != (((k >> 1) >= 100u) && ((k >> 1) < 449u))) bad++;
    }
    CHECK(bad == 0u, "*** W5 (c) HSTART moved behind the beam (129 -> 100 from p 112) does not open line 132 (no period in window); line 133 opens at 100: %u periods differ", bad);
}

/* ------------------------------------------------------------------ *
 * W6 - reset
 * ------------------------------------------------------------------ */
static void test_w6(void)
{
    st4_t s;
    uint16_t clx;
    am_display_line_t l;
    unsigned k, inw = 0u;

    printf("W6: reset - the four bytes 0, the reset window closed, CLXDAT $0000\n");
    memset(&g_m, 0, sizeof(g_m));
    CHECK(am_machine_init(&g_m) == AM_OK, "a machine composes");
    clx = clx_read(&g_m);
    CHECK(clx == 0x0000u, "*** W6 CLXDAT after am_machine_init reads $%04x (want $0000)", clx);
    CHECK(am_machine_reset(&g_m) == AM_OK, "and is reset (am_machine_reset runs reset's own colour clocks with DIWSTRT = DIWSTOP = 0)");
    s = state_of(&g_m);
    CHECK(!s.present || (s.hdiw == 0u && s.vprev == 0u && s.pgate == 0u && s.vlast == 1u),
          "*** W6 after am_machine_reset: den_hdiw %u den_vprev %u den_pgate %u (want 0, 0, 0); den_vlast %u (want 1: the reset window's vertical half is open on line 0, VSTOP 256) (%s)",
          s.hdiw, s.vprev, s.pgate, s.vlast, s.present ? "read" : "state not present");
    /* on the machine tree this read merges collisions only up to two lines back (ADR-0085 D2), so it cannot see the reset's own line: the
     * read at line 3 below is that tree's check; on the Reference tree (which flushes) both reads see the reset ticks */
    clx = clx_read(&g_m);
    CHECK(clx == 0x0000u, "*** W6 CLXDAT after am_machine_reset reads $%04x (want $0000: the reset window is closed, so the continuous bit never sets; was $0001)", clx);
    park_the_copper(&g_m);
    while (g_m.timing.vpos < 3u) (void)elapse(&g_m, 1u);
    l = line_of(&g_m);
    for (k = 0u; k < l.units; k++) if (l.code[k] != 0u || l.colour[k] != 0u) inw++;
    clx = clx_read(&g_m);
    CHECK(l.units == LINE_PERIODS && inw == 0u && clx == 0x0000u, "*** W6 the first rows after reset: window closed (units %u, %u non-border periods), CLXDAT $%04x", l.units, inw, clx);
    /* the reset values themselves, set by hand then reset (RM12, RM13: a reset to 1 or no reset) */
    if (s.present) {
#if R0580_HAVE_RULE
        den_sync(&g_m);
        DSTATE(&g_m)->den_hdiw = 1u; DSTATE(&g_m)->den_vlast = 1u; DSTATE(&g_m)->den_vprev = 1u; DSTATE(&g_m)->den_pgate = 1u;
#endif
        reset_instruction(&g_m);
        s = state_of(&g_m);
        CHECK(s.hdiw == 0u && s.vlast == 0u && s.vprev == 0u && s.pgate == 0u, "*** W6 a reset zeroes all four bytes: %u %u %u %u", s.hdiw, s.vlast, s.vprev, s.pgate);
    }
}

/* ------------------------------------------------------------------ *
 * W7 - the vertical tail and its latch
 * ------------------------------------------------------------------ */
typedef struct { int last_open; } w7_ctx_t;   /* last_open: line VE-1's latched state as the case leaves it */
static int exp_w7(unsigned v, unsigned k, const void *cx)
{
    const w7_ctx_t *x = (const w7_ctx_t *)cx;
    unsigned p = k >> 1;
    if (p < B) {
        if (v == VE) return x->last_open;
        return vopen(v - 1u);
    }
    return vopen(v) && p >= 129u;
}
static void test_w7(void)
{
    w7_ctx_t c;
    wr_t w[1];
    unsigned k, pf = 0u;
    printf("W7: the vertical tail (B = %u): the last window line's tail in for p < B, out from B; the first line's p < B out; the latch\n", B);
    c.last_open = 1;
    CHECK(stage(&g_m, 129u, 465u, 0u) && run(&g_m, NULL, 0u, 1) && compare_rows("W7", "HSTOP 465", ROW0 + 2u, ROW0 + NROWS - 3u, exp_w7, &c),
          "*** W7 row %u (after the last window line %u): periods p < B IN, p >= B out; row %u (the first): p < B out", VE, VE - 1u, VS);
    /* the playfield tail periods 0..23 (p 0..11) are in window for every B: B >= 12 */
    if (row_ok(VE)) for (k = 0u; k < 24u; k++) if (!inwin(VE, k)) pf++;
    CHECK(pf == 0u, "*** W7 the playfield tail, row %u periods 0..23, in window (%u out)", VE, pf);
    /* the latch: a write that acts from row VE's hpos 0 or 1 does not reach back; one that acts from line VE-1's hpos 226 does */
    c.last_open = 1;
    w[0].v = VE - 1u; w[0].h = 226u; w[0].sel = AM_CHIPSET_CUSTOM_DIWSTOP; w[0].val = (uint16_t)(((VE - 1u) << 8) | (465u - 256u)); w[0].aux = 0u;
    {
        /* VSTOP VE-1 from row VE's clock 0: line VE-1's latched state stays open */
        w7_ctx_t c2 = { 1 };
        CHECK(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W7", "a write acting from row VE's hpos 0", VE, VE, exp_w7, &c2),
              "*** W7 a DIWSTOP write acting from row %u's hpos 0 (VSTOP %u) does not reach back: line %u's tail stays IN", VE, VE - 1u, VE - 1u);
        w[0].v = VE; w[0].h = 0u;
        CHECK(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W7", "a write acting from row VE's hpos 1", VE, VE, exp_w7, &c2),
              "*** W7 a DIWSTOP write acting from row %u's hpos 1 does not reach back", VE);
        w[0].v = VE - 1u; w[0].h = 225u; c2.last_open = 0;
        CHECK(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 1u, 1) && compare_rows("W7", "a write acting from line VE-1's hpos 226", VE, VE, exp_w7, &c2),
              "*** W7 a DIWSTOP write acting from line %u's hpos 226 (its last colour clock) closes its latched state: the tail is out", VE - 1u);
    }
}

/* ------------------------------------------------------------------ *
 * W8 - sprites at horizontal 0, 1, 2, 454, 455
 * ------------------------------------------------------------------ */
static void test_w8(void)
{
    static const unsigned xs[5] = { 0u, 1u, 2u, 454u, 455u };
    unsigned i;
    printf("W8: a sprite at horizontal 0, 1 never starts; 2 starts at c = 2; 454/455 start in row v+1's colour clock 0\n");
    for (i = 0u; i < 5u; i++) {
        unsigned v, k, bad = 0u, shown = 0u;
        wr_t w[NROWS];
        unsigned nw = 0u;
        /* a held window (HSTART 2, HSTOP 465) with a load acting from hpos B/2 + 2 of every line (period kl = 4 (B/2 + 2), p > B for each
         * B in {15, 30, 36}): every period from the row's start is in window except [B, kl) of each row (the gate: cleared at B, reopened
         * by the load) */
        for (v = ROW0; v < ROW0 + NROWS - 1u; v++) { w[nw].v = (uint16_t)v; w[nw].h = (uint16_t)(B / 2u + 1u); w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0u; w[nw].aux = 0u; nw++; }
        if (!stage(&g_m, 2u, 465u, 0u)) { bad++; }
        else {
            sprite_at(&g_m, 0u, xs[i], 0xFFFFu);
            if (!run(&g_m, w, nw, 0)) bad++;
        }
        for (v = VS + 1u; v < VE && !bad; v++) {
            if (!row_ok(v)) { bad++; break; }
            for (k = 0u; k < LINE_PERIODS; k++) {
                unsigned p = k >> 1;
                int win = (p < B) || k >= 4u * (B / 2u + 2u);   /* rows VS+1..VE-1: line v-1 open, its gate open (the load) */
                int cover;
                if (xs[i] < 2u) cover = 0;
                else if (xs[i] == 2u) cover = (k >= 4u && k < 36u);
                else cover = (k >= 2u * (xs[i] - 454u) && k < 2u * (xs[i] - 454u) + 32u);
                if ((g_col[v - ROW0][k] == PROBE_RGB) != (cover && win)) bad++;
                if (g_col[v - ROW0][k] == PROBE_RGB) shown++;
            }
        }
        CHECK(bad == 0u && (xs[i] < 2u ? shown == 0u : shown > 0u), "*** W8 horizontal %u: %s (%u periods shown)", xs[i],
              xs[i] < 2u ? "never starts (c never takes 0 or 1)" : xs[i] == 2u ? "starts at c = 2 (period 4)" : "starts in the next row's colour clock 0", shown);
    }
}

/* ------------------------------------------------------------------ *
 * W9 - collisions in the tail
 * ------------------------------------------------------------------ */
static void test_w9(void)
{
    unsigned hk;
    printf("W9: a sprite-playfield overlap in the tail registers with the window set, not with it closed (HSTOP 454)\n");
    for (hk = 0u; hk < 2u; hk++) {
        unsigned hstop = hk ? 454u : 465u;
        wr_t w[4];
        int ok;
        /* CLXCON: plane 1 enabled, match value 1 (bit 6 ENBP1, bit 0 MVBP1): CLXDAT bit 1 = odd planes to sprite 0/1 */
        w[0].v = 128u; w[0].h = 96u; w[0].sel = ACT_CLX; w[0].val = 0u; w[0].aux = 0u;             /* cleared (the machine merges two lines back) */
        w[1].v = 130u; w[1].h = 222u; w[1].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[1].val = 0xFFFFu; w[1].aux = 0u;   /* the word lands in row 131's periods 0..21 */
        w[2].v = 130u; w[2].h = 223u; w[2].sel = ACT_SPRITE; w[2].val = 454u; w[2].aux = 0u;     /* a sprite at 454: row 131's periods 0..31 */
        w[3].v = 134u; w[3].h = 96u; w[3].sel = ACT_CLX; w[3].val = 0u; w[3].aux = 0u;            /* read: lines up to 132 merged on either tree */
        ok = stage(&g_m, 129u, hstop, 1u);
        if (ok) { chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, 0x0041u); ok = run(&g_m, w, 4u, 0); }
        CHECK(ok && g_nclx == 2u && (hk ? (g_clx[1] & 0x0002u) == 0u : (g_clx[1] & 0x0002u) != 0u),
              "*** W9 HSTOP %u: CLXDAT read at line 134 = $%04x: sprite 0 to odd planes %s", hstop, g_nclx == 2u ? g_clx[1] : 0xEEEEu,
              hk ? "NOT registered (the window closed at c = 454)" : "registered (the tail is in window)");
    }
}

/* ------------------------------------------------------------------ *
 * W10 - the serializer across the wrap
 * ------------------------------------------------------------------ */
static void test_w10(void)
{
    unsigned hk, pf1h;
    printf("W10: a word loaded at the line's end appears in row v+1's periods 0..21 (PF1H 0) / 0..23 (PF1H 1) with the window open, hidden with it closed\n");
    for (pf1h = 0u; pf1h < 2u; pf1h++) {
        for (hk = 0u; hk < 2u; hk++) {
            unsigned hstop = hk ? 449u : 465u, k, bad = 0u, lo = 0u, hi = 22u + 2u * pf1h;
            wr_t w[2];
            w[0].v = 130u; w[0].h = 222u; w[0].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[0].val = 0xFFFFu; w[0].aux = 0u;
            w[1].v = 131u; w[1].h = 2u; w[1].sel = ACT_STATE; w[1].val = 0u; w[1].aux = 0u;
            if (!stage(&g_m, 129u, hstop, 1u)) { bad++; }
            else {
                chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, (uint16_t)pf1h);
                if (!run(&g_m, w, 2u, 0) || !row_ok(131u)) bad++;
            }
            if (!bad) for (k = 0u; k < 40u; k++) {
                int want = (!hk && k >= lo && k < hi);
                if ((g_col[131u - ROW0][k] == PF_RGB) != want) bad++;
            }
            CHECK(bad == 0u, "*** W10 PF1H %u HSTOP %u: row 131's periods %u..%u %s (%u periods differ)", pf1h, hstop, lo, hi - 1u,
                  hk ? "hidden (the window closed at 449)" : "show the word (the tail, in window)", bad);
        }
    }
}

/* ------------------------------------------------------------------ *
 * W11 - rows stay Agnus lines
 * ------------------------------------------------------------------ */
static void test_w11(void)
{
    unsigned v, bad = 0u;
    printf("W11: rows stay Agnus lines - 908 units, the vpos sequence, on a held window\n");
    if (!(stage(&g_m, 129u, 465u, 1u) && run(&g_m, NULL, 0u, 1))) bad++;
    for (v = ROW0 + 1u; v < ROW0 + NROWS - 1u && !bad; v++) if (!g_have[v - ROW0] || g_units[v - ROW0] != LINE_PERIODS || g_vpos[v - ROW0] != v) bad++;
    CHECK(bad == 0u, "*** W11 rows %u..%u: each 908 units, its own vpos, in order", ROW0 + 1u, ROW0 + NROWS - 2u);
}

/* ------------------------------------------------------------------ *
 * W12 - NTSC smoke
 * ------------------------------------------------------------------ */
static void test_w12(void)
{
    /* RE-1.4: "a program on the NTSC profile runs, deterministic twice, equal in both trees (no picture assertion)". Here: the run twice
     * in this tree, the row hashes equal; the tree equality is T-DIFF's (run_right_edge_diff.sh, the NTSC program). THE MACHINE TREE
     * REFUSES AN NTSC MACHINE AT INIT (am_machine.c, ADR-0066 D1, "PAL only"); as R0557's test does, the composition's status is
     * ignored for NTSC and the standard asserted. The machine tree builds NO Denise on NTSC (am_machine.c:202-206), so its rows are
     * empty and this check is a determinism smoke only there: Gate 3 finding G3-F1 (gate3_implementation_notes.txt). */
    uint64_t hsum[2] = { 0u, 0u };
    unsigned run_i, v, k;
    printf("W12: the NTSC profile, deterministic twice\n");
    for (run_i = 0u; run_i < 2u; run_i++) {
        uint64_t hsh = 1469598103934665603ull;
        memset(&g_m, 0, sizeof(g_m));
        (void)am_machine_init_with_profile(&g_m, &am_machine_profile_a500_ntsc);
        park_the_copper(&g_m);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, BORDER_RGB);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 17u), PROBE_RGB);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_SPR_IN_FRONT);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, diwstrt(129u));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, diwstop(465u));
        sprite_at(&g_m, 0u, 454u, 0xFFFFu);
        for (v = 0u; v < 140u; v++) {
            uint16_t line = g_m.timing.vpos;
            am_display_line_t l;
            while (g_m.timing.vpos == line) if (!elapse(&g_m, 1u)) break;
            l = line_of(&g_m);
            hsh = (hsh ^ l.vpos) * 1099511628211ull; hsh = (hsh ^ l.units) * 1099511628211ull;
            for (k = 0u; k < l.units; k++) hsh = (hsh ^ l.colour[k]) * 1099511628211ull;
        }
        hsum[run_i] = hsh;
    }
    CHECK(g_m.timing.standard == AM_TIMING_STANDARD_NTSC && hsum[0] == hsum[1], "W12 NTSC: the standard is NTSC and two runs give the same row hash %016llx", (unsigned long long)hsum[0]);
}

/* ------------------------------------------------------------------ *
 * W13 - the gate
 * ------------------------------------------------------------------ */
typedef struct { unsigned hstart, hstop; unsigned load_k; int fresh; } g_ctx_t;   /* load_k: the first period with the gate opened by the load */
static int exp_gate(unsigned v, unsigned k, const void *cx)
{
    const g_ctx_t *x = (const g_ctx_t *)cx;
    unsigned p = k >> 1;
    if (p < B) {
        /* row v's tail periods: line v-1's state. Held (fresh = 0): open iff line v-1 is open (its gate opened by its HSTART or load).
         * Fresh (HSTOP 449): hpos 0 closed; [HSTART, B) open on the HSTART match when HSTART < B, iff line v-1 is open */
        if (!x->fresh) return vopen(v - 1u) && (x->hstart >= 2u || k >= 4u || 1);
        if (k < 4u) return 0;
        return vopen(v - 1u) && x->hstart < B && p >= x->hstart;
    }
    if (!vopen(v)) return 0;
    if (x->fresh && p >= x->hstop) return 0;
    if (x->hstart >= B && p >= x->hstart) return 1;
    return k >= x->load_k;
}
static void test_w13(void)
{
    unsigned i;
    printf("W13: the picture line's gate (B = %u)\n", B);
    /* (1) a held line, sprites at B+2, B+40, HSTART-1 (and 454: (3)), the first load right of HSTART: [B, HSTART) out, HSTART on in */
    {
        static const unsigned hs1[2] = { 129u, 0u };
        for (i = 0u; i < 2u; i++) {
            unsigned hstart = (i == 0u) ? hs1[0] : B;   /* HSTART = B: the clear before the match (RM45) */
            wr_t w[NROWS + 2u];
            unsigned nw = 0u, v, k, bad = 0u, nspr = 0u;
            g_ctx_t c = { hstart, 465u, 4u * 81u, 0 };
            for (v = ROW0; v < ROW0 + NROWS - 1u; v++) { w[nw].v = (uint16_t)v; w[nw].h = 80u; w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0u; w[nw].aux = 0u; nw++; }
            w[nw].v = 125u; w[nw].h = 96u; w[nw].sel = ACT_CLX; w[nw].val = 0u; w[nw].aux = 0u; nw++;   /* clear */
            w[nw].v = 139u; w[nw].h = 96u; w[nw].sel = ACT_CLX; w[nw].val = 0u; w[nw].aux = 0u; nw++;   /* the sum of the window lines, either tree */
            if (!stage(&g_m, hstart, 465u, 0u)) { bad++; }
            else {
                sprite_at(&g_m, 0u, B + 2u, 0xFFFFu);
                sprite_at(&g_m, 1u, B + 40u, 0xFFFFu);
                sprite_at(&g_m, 2u, hstart - 1u, 0xFFFFu);
                sprite_at(&g_m, 4u, 454u, 0xFFFFu);
                if (!run(&g_m, w, nw, 0)) bad++;
            }
            for (v = VS + 1u; v < VE && !bad; v++) {
                if (!row_ok(v)) { bad++; break; }
                for (k = 0u; k < LINE_PERIODS; k++) {
                    unsigned p = k >> 1;
                    int s0 = p >= B + 2u && p < B + 18u, s1 = p >= B + 40u && p < B + 56u, s2 = p + 1u >= hstart && p < hstart + 15u, s4 = k < 32u;
                    int cover = s0 || s1 || s2 || s4;
                    int shown = g_col[v - ROW0][k] != BORDER_RGB;
                    int want = cover && exp_gate(v, k, &c);
                    if (shown != want) { if (bad < 3u) printf("  *** W13 (1) HSTART %u row %u period %u: shown %d want %d\n", hstart, v, k, shown, want); bad++; }
                    if (shown) nspr++;
                }
            }
            CHECK(bad == 0u && nspr > 0u, "*** W13 (1)/(3) HSTART %u, a held line: the sprites at B+2 and B+40 and the pixel at HSTART-1 hidden, HSTART on shown; "
                  "the sprite at 454 shown in the tail (p < B) only (%u periods differ)", hstart, bad);
            if (i == 0u)
                CHECK(g_nclx == 2u && (g_clx[1] & 0x0222u) == 0u && (g_clx[1] & 0x000Cu) == 0x000Cu,
                      "*** W13 (1) no collision of the sprites in [B, HSTART) (sprites 0, 1: bits 1, 5, 9 clear), the sprites at HSTART - 1 and 454 registered (bits 2, 3): CLXDAT $%04x",
                      g_nclx == 2u ? g_clx[1] : 0xEEEEu);
        }
    }
    /* (2) the first load LEFT of HSTART, at hpos 41 (p 82): out on [B, 82), in from 82; data shown from the load */
    {
        wr_t w[NROWS];
        unsigned nw = 0u, v, k, bad = 0u, data = 0u;
        g_ctx_t c = { 129u, 465u, 4u * 41u, 0 };
        for (v = ROW0; v < ROW0 + NROWS - 1u; v++) { w[nw].v = (uint16_t)v; w[nw].h = 40u; w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0xFFFFu; w[nw].aux = 0u; nw++; }
        if (!(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, nw, 1))) bad++;
        if (!bad && !compare_rows("W13", "(2) the first load left of HSTART", ROW0 + 2u, ROW0 + NROWS - 3u, exp_gate, &c)) bad++;
        CHECK(bad == 0u, "*** W13 (2) a held line whose first load (hpos 41, p 82) is left of HSTART 129: out on [B, 82), IN from 82 (sprites shown from the load)");
        /* the data: BPU 1, no probe - the word shows from its first output period 4 x 41 + 6 = 170 to 201 */
        bad = 0u;
        if (!(stage(&g_m, 129u, 465u, 1u) && run(&g_m, w, nw, 0))) bad++;
        for (v = VS + 1u; v < VE && !bad; v++) for (k = 160u; k < 210u; k++) {
            int want = (k >= 170u && k < 202u);
            if ((g_col[v - ROW0][k] == PF_RGB) != want) bad++;
            if (want && g_col[v - ROW0][k] == PF_RGB) data++;
        }
        CHECK(bad == 0u && data > 0u, "*** W13 (2) the data loaded at hpos 41 shows from its first output period (170) left of HSTART (%u periods differ)", bad);
    }
    /* (4) no load and no HSTART match after a held line (HSTART set to 0 on line 131 after its tail): out from B to the line's end, the next row's tail out */
    {
        wr_t w[1];
        unsigned k, bad = 0u;
        w[0].v = 131u; w[0].h = (uint16_t)(B / 2u + 2u); w[0].sel = AM_CHIPSET_CUSTOM_DIWSTRT; w[0].val = diwstrt(0u); w[0].aux = 0u;
        if (!(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 1u, 1))) bad++;
        if (!bad) {
            for (k = 0u; k < LINE_PERIODS; k++) {
                unsigned p = k >> 1;
                if (inwin(131u, k) != (p < B)) bad++;     /* line 130's tail in, then nothing */
                if (inwin(132u, k)) bad++;                /* line 131's tail out (its gate closed), and no match on 132 */
            }
        }
        CHECK(bad == 0u, "*** W13 (4) a held line with no load and no HSTART match: out from B to its end; the next row's tail out (%u periods differ)", bad);
    }
    /* (5) HSTART in {2, B-1}, held and fresh: out on [B, first load), in from the load (hpos 41) */
    {
        unsigned hs5[2] = { 2u, B - 1u };
        unsigned fr;
        for (i = 0u; i < 2u; i++) for (fr = 0u; fr < 2u; fr++) {
            wr_t w[NROWS];
            unsigned nw = 0u, v;
            char what[80];
            g_ctx_t c = { hs5[i], fr ? 449u : 465u, 4u * 41u, (int)fr };
            for (v = ROW0; v < ROW0 + NROWS - 1u; v++) { w[nw].v = (uint16_t)v; w[nw].h = 40u; w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0u; w[nw].aux = 0u; nw++; }
            snprintf(what, sizeof(what), "(5) HSTART %u %s", hs5[i], fr ? "fresh (HSTOP 449)" : "held (HSTOP 465)");
            CHECK(stage(&g_m, hs5[i], c.hstop, 0u) && run(&g_m, w, nw, 1) && compare_rows("W13", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_gate, &c),
                  "*** W13 %s: [HSTART, B) as the vertical state of the line before gives; out on [B, the load); in from it", what);
        }
    }
    /* (6) a load in the colour clock of the clear, keyed before den_tick: cleared; one clock later: opens */
    {
        unsigned hc = B / 2u, later;   /* the clock holding the clear: p = B at hpos B/2 (q 0 for even B, q 2 for odd) */
        for (later = 0u; later < 2u; later++) {
            wr_t w[NROWS];
            unsigned nw = 0u, v;
            char what[96];
            g_ctx_t c = { 129u, 465u, later ? 4u * (hc + 1u) : 4u * 129u, 0 };   /* cleared: the gate opens only at HSTART (k = 258) */
            if (!later) c.load_k = 2u * 129u;
            for (v = ROW0; v < ROW0 + NROWS - 1u; v++) { w[nw].v = (uint16_t)v; w[nw].h = (uint16_t)(hc - 1u + later); w[nw].sel = AM_CHIPSET_CUSTOM_BPL1DAT; w[nw].val = 0u; w[nw].aux = 0u; nw++; }
            snprintf(what, sizeof(what), "(6) a load acting from hpos %u (the clear's clock %u%s)", hc + later, hc, later ? " + 1" : "");
            CHECK(stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, nw, 1) && compare_rows("W13", what, ROW0 + 2u, ROW0 + NROWS - 3u, exp_gate, &c),
                  "*** W13 %s: %s", what, later ? "opens the gate from its clock" : "is cleared by the clear in the same clock (out until HSTART)");
        }
    }
    /* (7) RESET mid-line with den_pgate set: all four 0 after */
    {
        wr_t w[3];
        st4_t a, b;
        w[0].v = 130u; w[0].h = 100u; w[0].sel = ACT_STATE; w[0].val = 0u; w[0].aux = 0u;
        w[1].v = 130u; w[1].h = 101u; w[1].sel = ACT_RESET; w[1].val = 0u; w[1].aux = 0u;
        w[2].v = 130u; w[2].h = 102u; w[2].sel = ACT_STATE; w[2].val = 0u; w[2].aux = 0u;
        if (stage(&g_m, 129u, 465u, 0u) && run(&g_m, w, 3u, 0) && g_nst == 2u) {
            a = g_st[0]; b = g_st[1];
            CHECK(!a.present || (a.pgate == 1u && a.hdiw == 1u && b.hdiw == 0u && b.pgate == 0u && b.vprev == 0u && b.vlast == 1u),
                  "*** W13 (7) a RESET at line 130, clock 101, with den_pgate %u and den_hdiw %u set: at clock 102 hdiw %u vlast %u vprev %u pgate %u (want 0, 1, 0, 0: vlast is the latch of clock 102, whose reset window is open vertically on lines 0..255) (%s)",
                  a.pgate, a.hdiw, b.hdiw, b.vlast, b.vprev, b.pgate, a.present ? "read" : "state not present");
        } else {
            CHECK(0, "*** W13 (7) the RESET scenario ran");
        }
    }
}

/* ------------------------------------------------------------------ *
 * TRACE MODE (T-DIFF, run_right_edge_diff.sh): one program, printed per colour clock (the four bytes) and per row (vpos, units,
 * a hash of colour/code/sprite presence). Both trees must print the same bytes.
 * ------------------------------------------------------------------ */
static uint32_t g_rng;
static uint32_t rnd(void) { g_rng = g_rng * 1103515245u + 12345u; return (g_rng >> 8) & 0xFFFFFFu; }

static int trace(const char *prog)
{
    /* the COUNT line's non-vacuity figures (7.3): line ends with HSTOP > 453; rows entered with den_hdiw set (a window carried across the
     * wrap, read at hpos 1); rows with a sprite present in hpos 0 (a channel at 454/455); held lines (den_hdiw set at hpos 1) whose gate
     * opened after the clear by a load and by the HSTART match, each counted */
    unsigned v, n_hstop = 0u, n_wrap = 0u, n_s454 = 0u, n_by_load = 0u, n_by_hstart = 0u, ntsc = 0, reset_at = 0u, held = 0u;
    int rand_prog = strncmp(prog, "random", 6) == 0;
    st4_t prev;
    uint64_t rh;
    if (strcmp(prog, "ntsc") == 0) ntsc = 1;
    memset(&g_m, 0, sizeof(g_m));
    if (ntsc) (void)am_machine_init_with_profile(&g_m, &am_machine_profile_a500_ntsc);   /* the machine refuses NTSC at init (ADR-0066 D1): run as composed, R0557's S3 */
    else if (am_machine_init(&g_m) != AM_OK) return 2;
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, BORDER_RGB);
    chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 1u), PF_RGB);
    chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 17u), PROBE_RGB);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_SPR_IN_FRONT);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(1));
    g_rng = rand_prog ? (uint32_t)(580u + (unsigned)atoi(prog + 6)) : 580u;
    if (strcmp(prog, "w3") == 0 || strcmp(prog, "reset") == 0 || ntsc) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, diwstrt(129u)); chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, diwstop(465u));
        sprite_at(&g_m, 0u, 454u, 0xFFFFu);
    } else if (strcmp(prog, "w2") == 0) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, diwstrt(129u)); chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, diwstop(455u));
        sprite_at(&g_m, 0u, 455u, 0xFFFFu);
    } else if (strcmp(prog, "w13") == 0) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, diwstrt(B - 1u)); chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, diwstop(465u));
        sprite_at(&g_m, 0u, B + 2u, 0xFFFFu);
    } else if (!rand_prog) return 2;
    if (strcmp(prog, "reset") == 0) reset_at = 131u * LINE_CCK + 60u;
    printf("TRACE %s B=%u\n", prog, B);
    memset(&prev, 0, sizeof(prev));
    for (v = 0u; v < 150u; v++) {
        uint16_t line = g_m.timing.vpos;
        am_display_line_t l;
        unsigned k;
        while (g_m.timing.vpos == line) {
            unsigned h;
            if (!elapse(&g_m, 1u)) return 2;
            h = g_m.timing.hpos;
            if (rand_prog && g_m.timing.vpos >= 100u) {
                uint32_t r = rnd();
                if ((r & 63u) == 0u) chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)(0x6400u | (rnd() & 0xFFu)));
                else if ((r & 63u) == 1u) chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, (uint16_t)(0xA000u | (rnd() & 0xFFu)));
                else if ((r & 63u) == 2u) sprite_at(&g_m, rnd() & 7u, rnd() % 512u, (uint16_t)rnd());
                else if ((r & 63u) == 3u) chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, (uint16_t)(rnd() & 0xFFu));
                else if ((r & 15u) == 4u) chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, (uint16_t)rnd());
                else if ((r & 255u) == 5u) chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, (uint16_t)(0xA0C8u | (rnd() & 0x37u)));
            } else if ((strcmp(prog, "w3") == 0 || strcmp(prog, "reset") == 0 || ntsc) && g_m.timing.vpos >= 100u && h == 150u) {
                chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0xF0F0u);
            } else if (strcmp(prog, "w13") == 0 && g_m.timing.vpos >= 100u && h == 40u) {
                chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0xFFFFu);
            }
            if (reset_at && (unsigned)g_m.timing.vpos * LINE_CCK + h == reset_at) { reset_instruction(&g_m); printf("RESET at %u %u\n", g_m.timing.vpos, h); }
            if (g_m.timing.vpos >= 100u) {
                st4_t s = state_of(&g_m);
                unsigned hs = (unsigned)(g_m.chipset.diwstrt & 0xFFu);
                printf("C %u %u %u %u %u %u\n", g_m.timing.vpos, h, s.hdiw, s.vlast, s.vprev, s.pgate);
                if (h == 1u) { held = s.hdiw; if (s.hdiw) n_wrap++; }
                /* the gate reopening on a held line, after the clear (2h >= B): by the HSTART match if HSTART's position is in this clock */
                if (held && h >= 1u && 2u * h >= B && prev.pgate == 0u && s.pgate == 1u) {
                    if (hs == 2u * h || hs == 2u * h + 1u) n_by_hstart++; else n_by_load++;
                }
                prev = s;
            }
            if (g_m.timing.vpos >= 100u && h == 226u && ((unsigned)(g_m.chipset.diwstop & 0xFFu) + 256u) > 453u) n_hstop++;
        }
        l = line_of(&g_m);
        rh = 1469598103934665603ull;
        for (k = 0u; k < l.units; k++) {
            rh = (rh ^ l.colour[k]) * 1099511628211ull; rh = (rh ^ l.code[k]) * 1099511628211ull; rh = (rh ^ l.sprites[k]) * 1099511628211ull;
        }
        if (l.vpos >= 100u && l.units >= 4u && (l.sprites[0] | l.sprites[1] | l.sprites[2] | l.sprites[3]) != 0u) n_s454++;
        if (l.vpos >= 100u) printf("R %u %u %016llx\n", l.vpos, l.units, (unsigned long long)rh);
    }
    printf("COUNT %s hstop_gt_453_line_ends %u rows_entered_open %u sprite_in_hpos0_rows %u held_gate_by_load %u held_gate_by_hstart %u\n",
           prog, n_hstop, n_wrap, n_s454, n_by_load, n_by_hstart);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "--trace") == 0) return trace(argv[2]);
    printf("R0580 T-WIN - the window as a flip-flop on Denise's counter, the vertical tail and the gate, in %s, B = %u%s\n", TREE_NAME, B,
           R0580_HAVE_RULE ? "" : " (the constant is NOT DEFINED in this tree: the unchanged rule, fail-first)");
    test_w1();
    test_w2();
    test_w3();
    test_w4();
    test_w5();
    test_w6();
    test_w7();
    test_w8();
    test_w9();
    test_w10();
    test_w11();
    test_w12();
    test_w13();
    printf("R0580 T-WIN %s B = %u: %d checks, %d failed\n", TREE_NAME, B, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
