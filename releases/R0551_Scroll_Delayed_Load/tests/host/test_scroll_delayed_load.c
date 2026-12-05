/*
 * R0551 - BPLCON1's scroll is a delayed load (ADR-0037 Amendment A1, RATIFIED
 * by Francesco 2026-11-02: "R0551: «R0551 A1: D1 a, D2 a, D3 a; sì";
 * specs/scroll_delayed_load.md sections 1 and 2).
 *
 * ONE SOURCE BUILT TWICE, as R0530's, R0531's and R0549's run tests are:
 * against aminds_machine (test_scroll_delayed_load) and, with
 * R0551_TREE_REFERENCE, against aminds_reference (test_scroll_delayed_load_ref).
 * The rule must hold in both trees.
 *
 *   R3 TABLE   every row of the specification's R3 table: plane 1 (and plane 2
 *              for T-ODDEVEN; both lines for T-ACROSS-HPOS0) of the finished
 *              line equals the interval list EXACTLY. Each row is also run
 *              through the embedded model below, which must give the same list
 *              (the table and the model are one specification).
 *   T-SWEEP    800 seeded random cases (docs/gate1_scratch/fuzz2.py's two
 *              generators, seed 551, replayed from sweep_cases.inc): the line
 *              equals the embedded model, period by period.
 *   T-EQUIV    under the identity's four conditions, every constant delay
 *              (lores 0-15, hires 0-7) and eight landing phases: the pixel
 *              placement is test_denise_playfield.c's pixel_period(k, d, hires).
 *   T-QUIET    den_pf_quiet: 0 while an entry is pending (M-QUIET), 1 once
 *              everything is loaded or dropped and the serializers are dry, and
 *              it stays; in the Reference den_hist stays as reset (unwritten);
 *              an entry pending across hpos 0 keeps the quiet run off.
 *   T-RESET-MID a RESET instruction while an entry is pending: the queue is
 *              emptied, no pixel of the word appears, quiet once dry (M-RESET).
 *   T-PIN-STATE over every two-writer sweep case, clock by clock: at most 3
 *              entries, left[P] at most 16, every age at most 69.
 *
 * THE EMBEDDED MODEL (model_run) is R1-R2 of the specification written as C
 * from the specification's text, per hires period, sharing NO code with either
 * tree (ADR-0051's C-M2 rule, as test_denise_hoists' preserved reference): it
 * removes dead entries WHEREVER they stand, the scratch instrument removed them
 * from the head only; T-SWEEP therefore also shows the two forms equal.
 *
 * THE HARNESS. test_denise_playfield.c's latch-driven helpers (stage,
 * drive_to_hpos, chip_write, finish_line, line_of) are RESTATED here, not
 * #included: that file reads m->denise, which the Reference's am_machine_t
 * does not have, so it cannot be compiled against aminds_reference (a
 * deviation from the specification's "reused by #include", recorded in
 * docs/gate3_implementation_notes.md; R0549's test restated R0496's harness the
 * same way). The bodies are that file's; only the two tree-dependent reads go
 * through the shim below.
 *
 * WRITTEN BEFORE THE CODE (his Q4 (a), the specification's section 2): on the
 * unchanged trees the state checks report "state not present" (the new fields
 * do not exist) and the picture checks fail exactly where M10 says (22 of the
 * 31 R3 rows); the result of that run is in docs/gate3_implementation_notes.md.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, message) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* a quiet CHECK for the large loops: only failures print */
#define QCHECK(cond, ...) \
    do { \
        g_checks++; \
        if (!(cond)) { \
            printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); \
            g_failures++; \
        } \
    } while (0)

#define BPLCON0_HIRES 0x8000u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))
#define LINE_CCK      227u
#define LINE_PERIODS  908u
#define COPPER_PARK   0x00002800u

/* ------------------------------------------------------------------ *
 * THE TREE SHIM: the two reads that differ between the trees
 * ------------------------------------------------------------------ */
#ifdef R0551_TREE_REFERENCE
#define TREE_NAME "the FROZEN REFERENCE tree"
/* the Reference's Denise state lives in am_chipset_t (R0551 appends den_dl after the last field) */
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
    /* the machine's (5b) clause: one am_chipset_reset, which resets Denise in this tree */
    (void)am_chipset_reset(&m->chipset);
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
    /* am_machine.c's (5b) clause exactly: the RESET entry at its clock, then the chipset */
    am_bus_den_reset_instr(&m->bus);
    (void)am_chipset_reset(&m->chipset);
}
#endif

/* ------------------------------------------------------------------ *
 * test_denise_playfield.c's latch-driven harness, restated
 * ------------------------------------------------------------------ */
static am_machine_t g_m;

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static int drive_to_hpos(am_machine_t *m, uint16_t target)
{
    unsigned guard = 0u;

    while (m->timing.hpos != target && guard < 4u * LINE_CCK) {
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
    }
    return m->timing.hpos == target;
}

static int finish_line(am_machine_t *m)
{
    uint16_t line = m->timing.vpos;
    unsigned guard = 0u;

    while (m->timing.vpos == line && guard < 2u * LINE_CCK) {
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
    }
    return m->timing.vpos != line;
}

/* the stage: past line 0, the Copper parked, the window wide open, nothing fetched */
static int stage(am_machine_t *m, uint16_t bplcon0)
{
    if (compose(m) != AM_OK) {
        return 0;
    }
    park_the_copper(m);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"): was DIWSTRT
     * $0000. HSTART 0 never matches Denise's counter (2..455), so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it
     * WIDE OPEN: on every line the gate's clear and the HSTART match fall on the same position, the clear first, so every period
     * from the first match on is in window (HSTOP 511 never matches). */
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    return finish_line(m);
}

/* ------------------------------------------------------------------ *
 * events and cases
 * ------------------------------------------------------------------ */
typedef struct { uint8_t h; char kind; uint16_t v1, v2; } ev_t;   /* 'W' BPL1DAT (+BPL2DAT = v2), 'C' BPLCON1, 'H' BPLCON0 HIRES */
typedef struct { uint8_t hires, bpu, init1, nev; ev_t ev[10]; } sweep_case_t;
#include "sweep_cases.inc"

/* Runs one line (two with `two`) of a case on the machine under test; codes[k] = the planar code of period k. */
static int run_machine(am_machine_t *m, int hires, unsigned bpu, unsigned init1, const ev_t *ev, unsigned nev,
                       int two, uint8_t *codes, unsigned *units)
{
    unsigned i, k;
    am_display_line_t l;

    if (!stage(m, (uint16_t)(BPU(bpu) | (hires ? BPLCON0_HIRES : 0u)))) return 0;
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON1, (uint16_t)init1);
    for (i = 0u; i < nev; i++) {
        if (!drive_to_hpos(m, ev[i].h)) return 0;
        if (ev[i].kind == 'W') {
            chip_write(m, AM_CHIPSET_CUSTOM_BPL2DAT, ev[i].v2);
            chip_write(m, AM_CHIPSET_CUSTOM_BPL1DAT, ev[i].v1);
        } else if (ev[i].kind == 'C') {
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON1, ev[i].v1);
        } else {
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(BPU(bpu) | (ev[i].v1 ? BPLCON0_HIRES : 0u)));
        }
    }
    if (!finish_line(m)) return 0;
    l = line_of(m);
    units[0] = l.units;
    for (k = 0u; k < LINE_PERIODS; k++) codes[k] = (k < l.units) ? l.code[k] : 0xFFu;
    if (two) {
        if (!finish_line(m)) return 0;
        l = line_of(m);
        units[1] = l.units;
        for (k = 0u; k < LINE_PERIODS; k++) codes[LINE_PERIODS + k] = (k < l.units) ? l.code[k] : 0xFFu;
    }
    return 1;
}

/* ------------------------------------------------------------------ *
 * THE EMBEDDED MODEL - specs/scroll_delayed_load.md R1-R2, per hires period
 * ------------------------------------------------------------------ */
#define M_DEPTH 3      /* R1: at most three pending words              */
#define M_OFFSET 6     /* D1-A1: the load offset (C-DN10's 6)          */
#define M_STALE 68     /* R2: dropped at the end of the period of age 68 */

/* planes 1 and 2 only (one per parity): codes[u] = out1 | out2 << 1 for u in [0, nclk*4) */
static void model_run(int hires, unsigned init1, const ev_t *ev, unsigned nev, unsigned nclk, uint8_t *codes)
{
    struct { uint16_t w[2]; int age; int pend[2]; } q[M_DEPTH];
    int n = 0;
    uint16_t sr[2] = { 0u, 0u };
    int left[2] = { 0, 0 };
    int out[2] = { 0, 0 };
    unsigned bplcon1 = init1;
    unsigned clk, i;

    for (clk = 0u; clk < nclk; clk++) {
        int d[2], qq, P, j;
        /* a write at clock h lands after h's tick and acts from h + 1 (C-DN1) */
        for (i = 0u; i < nev; i++) {
            if ((unsigned)ev[i].h + 1u != clk) continue;
            if (ev[i].kind == 'H') hires = ev[i].v1 ? 1 : 0;
            else if (ev[i].kind == 'C') bplcon1 = ev[i].v1;
            else {                                                    /* R1: a landing */
                if (n == M_DEPTH) { for (j = 1; j < n; j++) q[j - 1] = q[j]; n--; }   /* the oldest discarded */
                q[n].w[0] = ev[i].v1; q[n].w[1] = ev[i].v2; q[n].age = 0; q[n].pend[0] = q[n].pend[1] = 1; n++;
            }
        }
        d[0] = (int)(bplcon1 & 15u); d[1] = (int)((bplcon1 >> 4) & 15u);
        if (hires) { d[0] &= 7; d[1] &= 7; }                          /* C-DN12 (D2 a) */
        for (qq = 0; qq < 4; qq++) {
            int W = hires ? 16 : 32;
            for (P = 0; P < 2; P++) {
                int T = M_OFFSET + 2 * d[P];
                for (j = 0; j < n; j++) {                             /* oldest first; does not stop at a match */
                    if (q[j].pend[P] && q[j].age >= T && ((q[j].age - T) % W) == 0) {
                        int o;
                        sr[P] = q[j].w[P]; left[P] = 16; q[j].pend[P] = 0;
                        for (o = 0; o < j; o++) q[o].pend[P] = 0;     /* THE RULE: every older entry pending for P dropped */
                    }
                }
            }
            if (hires || (qq & 1) == 0) {                             /* a pixel boundary (Case A) */
                for (P = 0; P < 2; P++) {
                    if (left[P] > 0) { out[P] = (sr[P] >> 15) & 1; sr[P] = (uint16_t)(sr[P] << 1); left[P]--; }
                    else out[P] = 0;                                  /* C-DN5 */
                }
            }
            codes[4u * clk + (unsigned)qq] = (uint8_t)(out[0] | (out[1] << 1));
            for (j = 0; j < n; j++) q[j].age++;
            {   /* removal anywhere: nothing pending, or age now above 68 */
                int r = 0;
                for (j = 0; j < n; j++) {
                    if ((q[j].pend[0] || q[j].pend[1]) && q[j].age <= M_STALE) q[r++] = q[j];
                }
                n = r;
            }
        }
    }
}

/* ------------------------------------------------------------------ *
 * intervals
 * ------------------------------------------------------------------ */
typedef struct { uint16_t a, b; } iv_t;

/* the periods where `bit` of codes[0..len) is set, as [a, b) intervals; returns the count (at most cap) */
static unsigned intervals(const uint8_t *codes, unsigned len, unsigned bit, iv_t *iv, unsigned cap)
{
    unsigned k, n = 0u;
    int in = 0;
    for (k = 0u; k <= len; k++) {
        int on = (k < len) && ((codes[k] >> bit) & 1u);
        if (on && !in) { if (n < cap) iv[n].a = (uint16_t)k; in = 1; }
        if (!on && in) { if (n < cap) iv[n].b = (uint16_t)k; n++; in = 0; }
    }
    return n;
}

static void fmt_iv(char *buf, size_t sz, const iv_t *iv, unsigned n)
{
    unsigned i;
    size_t o = 0;
    buf[0] = '\0';
    if (n == 0u) { snprintf(buf, sz, "(nothing)"); return; }
    for (i = 0u; i < n && o + 16u < sz; i++) o += (size_t)snprintf(buf + o, sz - o, "%s[%u,%u)", i ? " " : "", iv[i].a, iv[i].b);
}

/* ------------------------------------------------------------------ *
 * THE R3 TABLE (specs/scroll_delayed_load.md section 1, transcribed)
 * ------------------------------------------------------------------ */
typedef struct {
    const char *name;
    uint8_t hires, bpu, init1, two;
    unsigned nev; ev_t ev[8];
    unsigned n1; iv_t p1[12];          /* plane 1, line 1 */
    unsigned n2; iv_t p2[4];           /* plane 2 (T-ODDEVEN) or line 2's plane 1 (two-line rows) */
} r3_row_t;

#define W_(h, v)       { (h), 'W', (v), 0u }
#define W2_(h, v, v2)  { (h), 'W', (v), (v2) }
#define C_(h, v)       { (h), 'C', (v), 0u }
#define H_(h, v)       { (h), 'H', (v), 0u }

static const r3_row_t k_r3[] = {
    { "T-CONST d0", 0, 1, 0x00, 0, 1, { W_(40, 0xffff) }, 1, { {170, 202} }, 0, {{0,0}} },
    { "T-CONST d5", 0, 1, 0x05, 0, 1, { W_(40, 0xffff) }, 1, { {180, 212} }, 0, {{0,0}} },
    { "T-CONST d12", 0, 1, 0x0c, 0, 2, { W_(40, 0xffff), W_(48, 0xf0f0) }, 2, { {194, 234}, {242, 250} }, 0, {{0,0}} },
    { "T-CONST d15", 0, 1, 0x0f, 0, 4, { W_(40, 0xffff), W_(48, 0xf0f0), W_(56, 0x0f0f), W_(64, 0xffff) },
      4, { {200, 240}, {248, 256}, {272, 280}, {288, 328} }, 0, {{0,0}} },
    { "T-DASH", 0, 1, 0x00, 0, 2, { W_(40, 0xffff), C_(44, 0xf) }, 1, { {170, 202} }, 0, {{0,0}} },
    { "T-INC-BEFORE", 0, 1, 0x00, 0, 4, { W_(40, 0xffff), C_(44, 5), W_(48, 0xffff), W_(56, 0xffff) },
      2, { {170, 202}, {212, 276} }, 0, {{0,0}} },
    { "T-INC-WINDOW", 0, 1, 0x00, 0, 5, { W_(40, 0xffff), W_(48, 0xffff), C_(49, 5), W_(56, 0xffff), W_(64, 0xffff) },
      2, { {170, 202}, {212, 308} }, 0, {{0,0}} },
    { "T-INC-AFTER", 0, 1, 0x00, 0, 5, { W_(40, 0xffff), W_(48, 0xffff), C_(51, 5), W_(56, 0xffff), W_(64, 0xffff) },
      2, { {170, 234}, {244, 308} }, 0, {{0,0}} },
    { "T-DEC-EARLY", 0, 1, 0x05, 0, 5, { W_(40, 0xffff), W_(48, 0xf0f0), C_(49, 0), W_(56, 0x0f0f), W_(64, 0xffff) },
      4, { {180, 210}, {218, 226}, {242, 250}, {258, 298} }, 0, {{0,0}} },
    { "T-DEC-MISS (low edge)", 0, 1, 0x05, 0, 5, { W_(40, 0xffff), W_(48, 0xf0f0), C_(50, 0), W_(56, 0x0f0f), W_(64, 0xffff) },
      3, { {180, 212}, {242, 250}, {258, 298} }, 0, {{0,0}} },
    { "T-DEC-MISS (high edge)", 0, 1, 0x05, 0, 5, { W_(40, 0xffff), W_(48, 0xf0f0), C_(52, 0), W_(56, 0x0f0f), W_(64, 0xffff) },
      3, { {180, 212}, {242, 250}, {258, 298} }, 0, {{0,0}} },
    { "T-DEC-LATE", 0, 1, 0x05, 0, 5, { W_(40, 0xffff), W_(48, 0xf0f0), C_(53, 0), W_(56, 0x0f0f), W_(64, 0xffff) },
      4, { {180, 220}, {228, 234}, {242, 250}, {258, 298} }, 0, {{0,0}} },
    { "T-DEC-LAST", 0, 1, 0x05, 0, 3, { W_(40, 0xffff), W_(48, 0xf0f0), C_(51, 0) },
      3, { {180, 212}, {234, 242}, {250, 258} }, 0, {{0,0}} },
    { "T-QUEUE-FOUR", 0, 1, 0x05, 0, 7,
      { W_(40, 0xffff), W_(48, 0xf0f0), C_(51, 0), W_(56, 0x0f0f), W_(64, 0xffff), W_(72, 0xf0f0), W_(80, 0x0f0f) },
      6, { {180, 212}, {242, 250}, {258, 306}, {314, 322}, {338, 346}, {354, 362} }, 0, {{0,0}} },
    { "T-OVERFLOW", 0, 1, 0x0f, 0, 4, { W_(40, 0xffff), W_(41, 0xf0f0), W_(42, 0x0f0f), W_(43, 0xaaaa) },
      9, { {204, 208}, {212, 214}, {216, 218}, {220, 222}, {224, 226}, {228, 230}, {232, 234}, {236, 238}, {240, 242} },
      0, {{0,0}} },
    { "T-ODDEVEN", 0, 2, 0x00, 0, 4, { W2_(40, 0xffff, 0xffff), C_(44, 0x30), W2_(48, 0xffff, 0xffff), W2_(56, 0xffff, 0xffff) },
      1, { {170, 266} }, 2, { {170, 202}, {208, 272} } },
    { "T-HIRES-INC", 1, 1, 0x00, 0, 5, { W_(40, 0xffff), C_(42, 5), W_(44, 0xffff), W_(48, 0xffff), W_(52, 0xffff) },
      2, { {170, 186}, {196, 244} }, 0, {{0,0}} },
    { "T-HIRES-CONST d3", 1, 1, 0x03, 0, 1, { W_(40, 0xffff) }, 1, { {176, 192} }, 0, {{0,0}} },
    { "T-HIRES-MASK d8", 1, 1, 0x08, 0, 1, { W_(40, 0xffff) }, 1, { {170, 186} }, 0, {{0,0}} },
    { "T-MIDWORD", 0, 1, 0x00, 0, 2, { W_(40, 0xffff), W_(43, 0xaaaa) },
      8, { {170, 184}, {186, 188}, {190, 192}, {194, 196}, {198, 200}, {202, 204}, {206, 208}, {210, 212} }, 0, {{0,0}} },
    { "T-NOLOAD", 0, 1, 0x00, 0, 2, { W_(40, 0xffff), C_(44, 7) }, 1, { {170, 202} }, 0, {{0,0}} },
    { "T-LOST", 0, 1, 0x05, 0, 3, { W_(40, 0xffff), C_(43, 0), W_(44, 0xf0f0) }, 2, { {186, 194}, {202, 210} }, 0, {{0,0}} },
    { "T-REMOVE", 0, 1, 0x05, 0, 5, { W_(40, 0xffff), C_(43, 0), W_(44, 0x0000), W_(45, 0x0000), W_(46, 0x0000) },
      0, {{0,0}}, 0, {{0,0}} },
    { "T-STALE", 0, 1, 0x0f, 0, 4, { W_(40, 0xffff), C_(47, 1), C_(50, 0xf), C_(56, 1) }, 0, {{0,0}}, 0, {{0,0}} },
    { "T-STALE-EDGE", 0, 1, 0x0f, 0, 3, { W_(40, 0xffff), C_(43, 1), C_(50, 0xf) }, 1, { {232, 264} }, 0, {{0,0}} },
    { "T-DROP-TWO", 0, 1, 0x05, 0, 4, { W_(40, 0xffff), W_(41, 0xf0f0), W_(42, 0x0f0f), C_(43, 0) },
      2, { {186, 194}, {202, 210} }, 0, {{0,0}} },
    { "T-HSW-UP d0", 0, 1, 0x00, 0, 2, { W_(40, 0xaaaa), H_(44, 1) },
      8, { {170, 172}, {174, 176}, {178, 180}, {181, 182}, {183, 184}, {185, 186}, {187, 188}, {189, 190} }, 0, {{0,0}} },
    { "T-HSW-UP d5", 0, 1, 0x05, 0, 2, { W_(40, 0xaaaa), H_(44, 1) },
      8, { {180, 181}, {182, 183}, {184, 185}, {186, 187}, {188, 189}, {190, 191}, {192, 193}, {194, 195} }, 0, {{0,0}} },
    { "T-HSW-DOWN d0", 1, 1, 0x00, 0, 2, { W_(40, 0xaaaa), H_(44, 0) },
      8, { {170, 171}, {172, 173}, {174, 175}, {176, 177}, {178, 179}, {180, 182}, {184, 186}, {188, 190} }, 0, {{0,0}} },
    { "T-ACROSS-HPOS0", 0, 1, 0x0f, 1, 1, { W_(222, 0xffff) }, 0, {{0,0}}, 1, { {20, 52} } },
    { "T-ACROSS-HPOS0 (inc)", 0, 1, 0x00, 1, 2, { W_(222, 0xffff), C_(223, 0xf) }, 0, {{0,0}}, 1, { {20, 52} } },
};

static int iv_equal(const iv_t *a, unsigned na, const iv_t *b, unsigned nb)
{
    unsigned i;
    if (na != nb) return 0;
    for (i = 0u; i < na; i++) if (a[i].a != b[i].a || a[i].b != b[i].b) return 0;
    return 1;
}

static uint8_t g_codes[2u * LINE_PERIODS];
static uint8_t g_model[2u * LINE_PERIODS];

static void t_r3_table(void)
{
    unsigned r;
    printf("R3 - the specification's table (%u rows), exactly, and the embedded model on the same rows\n",
           (unsigned)(sizeof(k_r3) / sizeof(k_r3[0])));
    for (r = 0u; r < sizeof(k_r3) / sizeof(k_r3[0]); r++) {
        const r3_row_t *t = &k_r3[r];
        unsigned units[2] = { 0u, 0u };
        iv_t got1[64], got2[64], mod1[64], mod2[64];
        unsigned g1, g2, m1, m2;
        char msg[1024], b1[400], b2[400];
        int ok;
        if (!run_machine(&g_m, t->hires, t->bpu, t->init1, t->ev, t->nev, t->two, g_codes, units)) {
            snprintf(msg, sizeof msg, "%s: the harness ran the case", t->name);
            CHECK(0, msg);
            continue;
        }
        model_run(t->hires, t->init1, t->ev, t->nev, t->two ? 2u * LINE_CCK : LINE_CCK, g_model);
        if (t->two) {
            g1 = intervals(g_codes, LINE_PERIODS, 0u, got1, 64u);
            g2 = intervals(g_codes + LINE_PERIODS, LINE_PERIODS, 0u, got2, 64u);
            m1 = intervals(g_model, LINE_PERIODS, 0u, mod1, 64u);
            m2 = intervals(g_model + LINE_PERIODS, LINE_PERIODS, 0u, mod2, 64u);
        } else {
            g1 = intervals(g_codes, LINE_PERIODS, 0u, got1, 64u);
            g2 = intervals(g_codes, LINE_PERIODS, 1u, got2, 64u);
            m1 = intervals(g_model, LINE_PERIODS, 0u, mod1, 64u);
            m2 = intervals(g_model, LINE_PERIODS, 1u, mod2, 64u);
        }
        /* the table against the model: one specification */
        ok = iv_equal(mod1, m1, t->p1, t->n1) && iv_equal(mod2, m2, t->p2, t->n2);
        snprintf(msg, sizeof msg, "%s: the embedded model draws the table's intervals", t->name);
        CHECK(ok, msg);
        /* the tree against the table */
        ok = units[0] == LINE_PERIODS && (!t->two || units[1] == LINE_PERIODS)
             && iv_equal(got1, g1, t->p1, t->n1) && iv_equal(got2, g2, t->p2, t->n2);
        fmt_iv(b1, sizeof b1, got1, g1);
        fmt_iv(b2, sizeof b2, got2, g2);
        snprintf(msg, sizeof msg, "%s: %s draws the table's intervals (got %s%s%s)", t->name, TREE_NAME, b1,
                 (t->two || t->bpu == 2u) ? (t->two ? " | line 2: " : " | plane 2: ") : "",
                 (t->two || t->bpu == 2u) ? b2 : "");
        CHECK(ok, msg);
    }
}

/* ------------------------------------------------------------------ *
 * T-SWEEP
 * ------------------------------------------------------------------ */
static void t_sweep(const sweep_case_t *cases, const char *name)
{
    unsigned c, bad = 0u;
    char msg[256];
    for (c = 0u; c < 400u; c++) {
        const sweep_case_t *s = &cases[c];
        unsigned units[2] = { 0u, 0u };
        unsigned k;
        uint8_t mask = (s->bpu == 1u) ? 1u : 3u;
        int ok;
        if (!run_machine(&g_m, s->hires, s->bpu, s->init1, s->ev, s->nev, 0, g_codes, units)) { bad++; continue; }
        model_run(s->hires, s->init1, s->ev, s->nev, LINE_CCK, g_model);
        ok = units[0] == LINE_PERIODS;
        for (k = 0u; ok && k < LINE_PERIODS; k++) {
            if ((g_codes[k] & mask) != (g_model[k] & mask) || (g_codes[k] & (uint8_t)~mask) != 0u) ok = 0;
        }
        if (!ok) {
            bad++;
            if (bad <= 3u) printf("    %s case %u differs from the model (first period %u)\n", name, c, k ? k - 1u : 0u);
        }
    }
    snprintf(msg, sizeof msg, "T-SWEEP %s: 400 seeded cases (seed 551), %s equals the embedded model on every period (%u differ)",
             name, TREE_NAME, bad);
    CHECK(bad == 0u, msg);
}

/* ------------------------------------------------------------------ *
 * T-EQUIV - under the identity's conditions a constant delay is today's picture
 * ------------------------------------------------------------------ */
static void t_equiv(void)
{
    unsigned hires, d, ph, bad = 0u, runs = 0u;
    char msg[256];
    for (hires = 0u; hires < 2u; hires++) {
        for (d = 0u; d < (hires ? 8u : 16u); d++) {
            for (ph = 0u; ph < 8u; ph++) {
                /* two words one word apart (the DMA cadence: 8 colour clocks lores, 4 hires), landing at 40 + ph */
                unsigned h0 = 40u + ph, step = hires ? 4u : 8u, k, units[2];
                ev_t ev[2];
                uint8_t expect[LINE_PERIODS];
                unsigned first = 4u * (h0 + 1u) + 6u;      /* test_denise_playfield.c's LOAD_FIRST_PERIOD at h0 */
                ev[0].h = (uint8_t)h0; ev[0].kind = 'W'; ev[0].v1 = 0xF00Fu; ev[0].v2 = 0u;
                ev[1].h = (uint8_t)(h0 + step); ev[1].kind = 'W'; ev[1].v1 = 0x8421u; ev[1].v2 = 0u;
                memset(expect, 0, sizeof expect);
                for (k = 0u; k < 32u; k++) {    /* pixel_period(k, d, hires) for the two words' 32 pixels */
                    uint16_t word = (k < 16u) ? 0xF00Fu : 0x8421u;
                    unsigned bit = (word >> (15u - (k & 15u))) & 1u;
                    unsigned p = first + 2u * d + (hires ? k : 2u * k);
                    unsigned span = hires ? 1u : 2u, s;
                    for (s = 0u; s < span; s++) if (p + s < LINE_PERIODS) expect[p + s] = (uint8_t)bit;
                }
                runs++;
                if (!run_machine(&g_m, (int)hires, 1u, d, ev, 2u, 0, g_codes, units)) { bad++; continue; }
                for (k = 0u; k < LINE_PERIODS; k++) if ((g_codes[k] & 1u) != expect[k]) break;
                if (k != LINE_PERIODS) {
                    bad++;
                    if (bad <= 3u) printf("    T-EQUIV %s d=%u phase %u: period %u differs\n", hires ? "hires" : "lores", d, ph, k);
                }
            }
        }
    }
    snprintf(msg, sizeof msg, "T-EQUIV: %u constant-delay runs (lores 0-15, hires 0-7, eight phases) place every pixel at pixel_period(k, d, hires) (%u differ)",
             runs, bad);
    CHECK(bad == 0u, msg);
}

/* ------------------------------------------------------------------ *
 * the state tests (they need the new fields)
 * ------------------------------------------------------------------ */
#ifdef AM_DEN_DL_DEPTH
static unsigned dl_n(am_machine_t *m) { den_sync(m); return DSTATE(m)->den_dl.n; }

static void t_quiet(void)
{
    unsigned i, k;
    iv_t iv[8];
    unsigned niv;
    int pending_kept_off = 1, quiet_seen = 0, stayed = 1;

    printf("T-QUIET - the quiescence predicate with the pending words (D7-A1)\n");
    /* d = 15: the word waits 36 periods (nine colour clocks) with both serializers dry */
    CHECK(stage(&g_m, BPU(1)), "T-QUIET: the stage");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x000Fu);
    (void)drive_to_hpos(&g_m, 40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0xFFFFu);
    for (i = 41u; i <= 49u; i++) {
        (void)drive_to_hpos(&g_m, (uint16_t)i);
        den_sync(&g_m);
        if (DSTATE(&g_m)->den_dl.n != 1u || DSTATE(&g_m)->den_pf_quiet != 0u) pending_kept_off = 0;
    }
    CHECK(pending_kept_off, "T-QUIET: while the word is pending (clocks 41-49, both serializers dry) den_pf_quiet stays 0 and one entry waits (M-QUIET)");
    for (i = 50u; i < 220u; i++) {
        (void)drive_to_hpos(&g_m, (uint16_t)i);
        den_sync(&g_m);
        if (DSTATE(&g_m)->den_pf_quiet != 0u) quiet_seen = 1;
        else if (quiet_seen) stayed = 0;
    }
    den_sync(&g_m);
    CHECK(DSTATE(&g_m)->den_dl.n == 0u && DSTATE(&g_m)->den_dl.left[0] == 0u && DSTATE(&g_m)->den_dl.left[1] == 0u
          && DSTATE(&g_m)->den_sr_left == 0u,
          "T-QUIET: after the word has shifted out nothing is pending and both bits-left counts are 0 (den_sr_left = their larger, 0)");
    CHECK(quiet_seen && stayed, "T-QUIET: den_pf_quiet becomes 1 once the serializers are dry and nothing is pending, and stays 1");
    (void)finish_line(&g_m);
    {
        am_display_line_t l = line_of(&g_m);
        for (k = 0u; k < LINE_PERIODS; k++) g_codes[k] = (k < l.units) ? l.code[k] : 0u;
    }
    niv = intervals(g_codes, LINE_PERIODS, 0u, iv, 8u);
    CHECK(niv == 1u && iv[0].a == 200u && iv[0].b == 232u, "T-QUIET: the pending word is shown at [200,232) (the predicate did not gate it)");
#ifdef R0551_TREE_REFERENCE
    {
        unsigned p, zero = 1;
        for (p = 0u; p < 6u; p++) if (g_m.chipset.den_hist[p] != 0u) zero = 0;
        CHECK(zero, "T-QUIET (Reference): den_hist is unwritten - its six words are as reset after a displayed word (R-DNHIST-REF)");
    }
#endif
    /* T-ACROSS-HPOS0 as a state test: a word landing at 222 with d = 15 is pending across hpos 0 */
    CHECK(stage(&g_m, BPU(1)), "T-ACROSS-HPOS0 (state): the stage");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x000Fu);
    (void)drive_to_hpos(&g_m, 222u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0xFFFFu);
    (void)drive_to_hpos(&g_m, 1u);
    den_sync(&g_m);
    CHECK(DSTATE(&g_m)->den_dl.n == 1u && DSTATE(&g_m)->den_pf_quiet == 0u,
          "T-ACROSS-HPOS0 (state): at hpos 1 of the next line the entry is still pending and den_pf_quiet is 0, so no quiet run is taken across it");
    (void)drive_to_hpos(&g_m, 4u);
    den_sync(&g_m);
    CHECK(DSTATE(&g_m)->den_dl.n == 1u && DSTATE(&g_m)->den_pf_quiet == 0u,
          "T-ACROSS-HPOS0 (state): at hpos 4 (load at period 20, clock 5) it is still pending");
    (void)drive_to_hpos(&g_m, 6u);
    CHECK(dl_n(&g_m) == 0u, "T-ACROSS-HPOS0 (state): at hpos 6 it has loaded and left the queue");
}

static void t_reset_mid(void)
{
    unsigned i, k, empty_after = 0, quiet_after = 0;
    iv_t iv[8];
    unsigned niv;
    printf("T-RESET-MID - a RESET instruction while a word is pending (D7-A1, M-RESET)\n");
    /* d = 15 so that the word (landing at 40, load at period 200) is still pending at the reset (clock 44) */
    CHECK(stage(&g_m, BPU(1)), "T-RESET-MID: the stage");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x000Fu);
    (void)drive_to_hpos(&g_m, 40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0xFFFFu);
    (void)drive_to_hpos(&g_m, 44u);
    CHECK(dl_n(&g_m) == 1u, "T-RESET-MID: at clock 44 the word is pending");
    reset_instruction(&g_m);
    (void)drive_to_hpos(&g_m, 45u);
    den_sync(&g_m);
    empty_after = DSTATE(&g_m)->den_dl.n == 0u;
    CHECK(empty_after, "T-RESET-MID: after the reset the queue is empty");
    for (i = 46u; i < 60u; i++) (void)drive_to_hpos(&g_m, (uint16_t)i);
    den_sync(&g_m);
    quiet_after = DSTATE(&g_m)->den_pf_quiet == 1u && DSTATE(&g_m)->den_sr_left == 0u;
    CHECK(quiet_after, "T-RESET-MID: den_pf_quiet is 1 once the serializers are dry");
    (void)finish_line(&g_m);
    {
        am_display_line_t l = line_of(&g_m);
        for (k = 0u; k < LINE_PERIODS; k++) g_codes[k] = (k < l.units) ? l.code[k] : 0u;
    }
    niv = intervals(g_codes, LINE_PERIODS, 0u, iv, 8u);
    CHECK(niv == 0u, "T-RESET-MID: no pixel of that word on the line");
}

static void t_pin_state(void)
{
    unsigned c, bad_n = 0u, bad_left = 0u, bad_age = 0u, samples = 0u;
    char msg[256];
    printf("T-PIN-STATE - the state's bounds, every colour clock of the 400 two-writer cases\n");
    for (c = 0u; c < 400u; c++) {
        const sweep_case_t *s = &k_sweep_two_writers[c];
        unsigned i, h;
        if (!stage(&g_m, (uint16_t)(BPU(s->bpu) | (s->hires ? BPLCON0_HIRES : 0u)))) { bad_n++; continue; }
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, s->init1);
        i = 0u;
        for (h = 1u; h < LINE_CCK; h++) {
            unsigned e;
            if (!drive_to_hpos(&g_m, (uint16_t)h)) break;
            while (i < s->nev && s->ev[i].h == h) {
                if (s->ev[i].kind == 'W') {
                    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL2DAT, s->ev[i].v2);
                    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, s->ev[i].v1);
                } else {
                    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, s->ev[i].v1);
                }
                i++;
            }
            den_sync(&g_m);
            samples++;
            if (DSTATE(&g_m)->den_dl.n > 3u) bad_n++;
            if (DSTATE(&g_m)->den_dl.left[0] > 16u || DSTATE(&g_m)->den_dl.left[1] > 16u) bad_left++;
            for (e = 0u; e < DSTATE(&g_m)->den_dl.n && e < 3u; e++) if (DSTATE(&g_m)->den_dl.age[e] > 69u) bad_age++;
        }
    }
    snprintf(msg, sizeof msg, "T-PIN-STATE: over %u samples the pending count never exceeds 3 (%u), left[P] never exceeds 16 (%u), no age exceeds 69 (%u)",
             samples, bad_n, bad_left, bad_age);
    CHECK(bad_n == 0u && bad_left == 0u && bad_age == 0u, msg);
}
#endif /* AM_DEN_DL_DEPTH */

int main(void)
{
    printf("test_scroll_delayed_load (R0551, ADR-0037 A1) - %s\n", TREE_NAME);
    t_r3_table();
    printf("T-SWEEP - the line against the embedded model, period by period\n");
    t_sweep(k_sweep_general, "general");
    t_sweep(k_sweep_two_writers, "two writers");
    printf("T-EQUIV - a constant delay shows today's picture\n");
    t_equiv();
#ifdef AM_DEN_DL_DEPTH
    t_quiet();
    t_reset_mid();
    t_pin_state();
#else
    (void)den_sync; (void)reset_instruction;    /* their users are the state tests */
    printf("State tests (T-QUIET, T-ACROSS-HPOS0 state, T-RESET-MID, T-PIN-STATE)\n");
    CHECK(0, "the pending-load state (den_dl, AM_DEN_DL_DEPTH) is present in this tree - state not present");
#endif
    printf("\n%d check(s), %d failure(s) - %s\n", g_checks, g_failures, TREE_NAME);
    return g_failures == 0 ? 0 : 1;
}
