/*
 * test_games_g_vposw.c - R0565 G (Shinobi; Kickstart 1.3 itself): VPOSW bit 15 writes the frame flop (LOF), at once; a
 * non-interlaced field wrap KEEPS it (C-IL3 re-decided); the field ends at the line wrap that reaches base + LOF (C-IL7);
 * power-on and am_timing_reset give 0 and the RESET instruction leaves it (G3, G4). ADR-0040 Amendment A1 / ADR-0025
 * Amendment A1, RATIFIED 2026-11-22 (his Q3 a, G4 a); releases/R0565_Games_Corrections/specs/spec.md section G.
 *
 * A composed machine for the write path (the CPU writing $DFF02A through the bus), a bare am_timing_t for the tick
 * (T-G7, T-G12). Field lengths are measured as the CCK between two field wraps (timing.frame increments): 70,824 = 312 lines,
 * 71,051 = 313 lines (227 CCK a line, PAL).
 *
 * Fail-first: T-G1..T-G6 FAIL on the base (LOF is unwritable there and forced 0 at a non-interlaced wrap); T-G7..T-G12 are
 * regression guards. T-G12 compares two models of the tick that differ ONLY in the field test's spelling (== at every CCK,
 * the tick before R0565, against >= at the line wrap, C-IL7), both with A1's wrap rule, over a family of LACE sequences
 * with no mid-field LOF write: the clocks must be identical.
 */
#include "r0565_common.h"

#define X 0x00001000u
#define FIELD312 70824u
#define FIELD313 71051u

static am_machine_t *g_m;

static void setup(void)
{
    unsigned i;

    if (g_m != NULL) {
        free(g_m);
    }
    g_m = new_machine();
    for (i = 0u; i < 32u; i++) {
        seed16(g_m, X + 0x100u + 2u * i, 0x4E71u);
    }
    if (reset_to(g_m, R0565_SSP, X) != AM_OK) {
        fprintf(stderr, "reset failed\n");
        exit(2);
    }
    park_copper(g_m);
}

/* Executes one instruction placed at X (the pc is set to X first). */
static int exec_at_x(const uint16_t *w, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        seed16(g_m, X + 2u * i, w[i]);
    }
    g_m->cpu.pc = X;
    return am_machine_step(g_m) == AM_OK;
}

static int vposw(uint16_t value)
{
    const uint16_t p[] = { 0x33FCu, value, 0x00DFu, 0xF02Au };   /* MOVE.W #value,$00DFF02A */

    return exec_at_x(p, 4);
}

static uint16_t vposr(void)
{
    const uint16_t p[] = { 0x3039u, 0x00DFu, 0xF004u };   /* MOVE.W $00DFF004,D0 */

    (void)exec_at_x(p, 3);
    return (uint16_t)g_m->cpu.d[0];
}

static int to_beam(uint16_t v, uint16_t h)
{
    uint32_t guard = 3u * FIELD313;

    (void)am_bus_settle(&g_m->bus, &g_m->memory);
    while (!(g_m->timing.vpos == v && g_m->timing.hpos == h)) {
        if (guard-- == 0u || !elapse(g_m, 1u)) {
            return 0;
        }
    }
    return 1;
}

/* Runs to the next field wrap; returns the CCK at it. Records the largest vpos seen. */
static uint16_t g_max_vpos;
static uint64_t to_wrap(void)
{
    uint32_t frame = g_m->timing.frame;
    uint32_t guard = 3u * FIELD313;

    (void)am_bus_settle(&g_m->bus, &g_m->memory);
    while (g_m->timing.frame == frame && guard-- > 0u) {
        (void)elapse(g_m, 1u);
        if (g_m->timing.vpos > g_max_vpos) {
            g_max_vpos = g_m->timing.vpos;
        }
    }
    return g_m->timing.cck;
}

static uint16_t lines_per_frame(void)
{
    uint16_t n = 0u;

    (void)am_timing_lines_per_frame(&g_m->timing, &n);
    return n;
}

static void t_g1_g2(void)
{
    uint64_t c0, c1;
    unsigned f;
    int all313 = 1;

    printf("T-G1 / T-G2: VPOSW $8000 during line 255 of a short field: that field 313 lines; the next ten 313 (LACE 0)\n");
    setup();
    c0 = to_wrap();
    CHECK(g_m->timing.lof == 0u && g_m->timing.lace == 0u, "PAL, LACE 0, LOF 0 at the start of field N");
    CHECK(to_beam(255u, 20u) && vposw(0x8000u), "the CPU writes VPOSW $8000 at line 255");
    CHECK((vposr() & 0x8000u) != 0u, "*** T-G1: VPOSR read by the next instruction has bit 15 = 1 ($%04X)", (unsigned)g_m->cpu.d[0] & 0xFFFFu);
    CHECK(lines_per_frame() == 313u, "*** T-G1: am_timing_lines_per_frame reads 313 after the write (%u)", lines_per_frame());
    c1 = to_wrap();
    CHECK(c1 - c0 == FIELD313, "*** T-G1: field N wraps after line 312: %llu CCK (expected 71,051)", (unsigned long long)(c1 - c0));
    for (f = 0u; f < 10u; f++) {
        uint64_t c2 = to_wrap();

        if (c2 - c1 != FIELD313) {
            all313 = 0;
        }
        c1 = c2;
    }
    CHECK(all313, "*** T-G2: the ten following fields are 313 lines each (LACE 0: the flop is kept)");
}

static void t_g3(void)
{
    uint64_t c0, c1;

    printf("T-G3: LOF 1, VPOSW $0000 at line 100: that field 312 lines\n");
    setup();
    (void)to_beam(10u, 20u);
    (void)vposw(0x8000u);
    c0 = to_wrap();
    CHECK(g_m->timing.lof == 1u, "*** T-G3: LOF is 1 at the field's start");
    CHECK(to_beam(100u, 20u) && vposw(0x0000u), "VPOSW $0000 at line 100");
    c1 = to_wrap();
    CHECK(c1 - c0 == FIELD312, "*** T-G3: that field has 312 lines (%llu CCK)", (unsigned long long)(c1 - c0));
}

static void t_g4(void)
{
    uint64_t c0, c1, c2;

    printf("T-G4 (C-IL7, the line-312 case): LOF 1, VPOSW $0000 during line 312: the line completes, the field wraps after it\n");
    setup();
    (void)to_beam(10u, 20u);
    (void)vposw(0x8000u);
    c0 = to_wrap();
    g_max_vpos = 0u;
    CHECK(to_beam(312u, 100u), "*** T-G4: the long field reaches line 312");
    CHECK(vposw(0x0000u) && g_m->timing.vpos == 312u && g_m->timing.lof == 0u, "VPOSW $0000 lands during line 312 (LOF now 0)");
    c1 = to_wrap();
    CHECK(c1 - c0 == FIELD313, "*** T-G4: the field had 313 lines (%llu CCK)", (unsigned long long)(c1 - c0));
    c2 = to_wrap();
    CHECK(c2 - c1 == FIELD312, "*** T-G4: the next field has 312 (%llu CCK)", (unsigned long long)(c2 - c1));
    CHECK(g_max_vpos <= 312u, "*** T-G4: the clock never shows vpos 313 (max %u)", g_max_vpos);
}

static void t_g5(void)
{
    uint64_t c[6];
    uint16_t vp[5];
    unsigned i;

    printf("T-G5 (G2's consequence for C-IL2's phase): LOF 1 written, then LACE: the first interlaced field is SHORT\n");
    setup();
    (void)to_beam(10u, 20u);
    (void)vposw(0x8000u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPLCON0, AM_CHIPSET_BPLCON0_LACE);
    c[0] = to_wrap();
    for (i = 0u; i < 5u; i++) {
        (void)to_beam(20u, 20u);
        vp[i] = vposr();
        c[i + 1u] = to_wrap();
    }
    CHECK(c[1] - c[0] == FIELD312 && c[2] - c[1] == FIELD313 && c[3] - c[2] == FIELD312 && c[4] - c[3] == FIELD313,
          "*** T-G5: 312, 313, 312, 313 (%llu %llu %llu %llu)", (unsigned long long)(c[1] - c[0]), (unsigned long long)(c[2] - c[1]),
          (unsigned long long)(c[3] - c[2]), (unsigned long long)(c[4] - c[3]));
    CHECK((vp[0] & 0x8000u) == 0u && (vp[1] & 0x8000u) != 0u && (vp[2] & 0x8000u) == 0u,
          "*** T-G5: VPOSR bit 15 reads 0, 1, 0 in those fields");
    setup();
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPLCON0, AM_CHIPSET_BPLCON0_LACE);
    c[0] = to_wrap();
    c[1] = to_wrap();
    CHECK(c[1] - c[0] == FIELD313, "T-G5: with LOF 0 (no VPOSW write) the first interlaced field is long, as before (%llu)",
          (unsigned long long)(c[1] - c[0]));
}

static void t_g6(void)
{
    static const uint16_t p[] = { 0x4E70u };   /* RESET */
    uint64_t c0, c1;

    printf("T-G6 (G4, C-IL3): LOF 1, then a RESET instruction: LOF stays 1 and the fields stay 313\n");
    setup();
    (void)to_beam(10u, 20u);
    (void)vposw(0x8000u);
    CHECK(exec_at_x(p, 1) && g_m->timing.lof == 1u, "*** T-G6: LOF is 1 after the RESET instruction");
    c0 = to_wrap();
    c1 = to_wrap();
    CHECK(c1 - c0 == FIELD313, "*** T-G6: the following field is 313 lines (%llu)", (unsigned long long)(c1 - c0));
}

static void t_g7(void)
{
    am_timing_t t;

    printf("T-G7 (guard, G3): am_timing_reset gives LOF 0\n");
    (void)am_timing_init(&t, AM_TIMING_STANDARD_PAL);
    t.lof = 1u;
    (void)am_timing_reset(&t);
    CHECK(t.lof == 0u, "T-G7: LOF 0 after am_timing_reset");
}

static void t_g8_g10_g11(void)
{
    static const uint16_t pb[] = { 0x13FCu, 0x0080u, 0x00DFu, 0xF02Au };   /* MOVE.B #$80,$00DFF02A */
    static const uint16_t ph[] = { 0x33FCu, 0xFFFFu, 0x00DFu, 0xF02Cu };   /* MOVE.W #$FFFF,$00DFF02C (VHPOSW) */
    uint16_t v, h;
    am_bus_t *bus;

    printf("T-G8 (guard, CC-7): a byte write $80 to $DFF02A changes nothing\n");
    setup();
    (void)to_beam(40u, 20u);
    CHECK(exec_at_x(pb, 4) && g_m->timing.lof == 0u, "*** T-G8: LOF unchanged by the byte write");
    printf("T-G10 (guard): VPOSW $8001 at line 50 leaves vpos (V8 unclaimed); VHPOSW $FFFF moves nothing\n");
    (void)to_beam(50u, 20u);
    v = g_m->timing.vpos;
    CHECK(vposw(0x8001u) && g_m->timing.vpos == v && g_m->timing.lof == 1u, "T-G10: vpos still %u after VPOSW $8001 (LOF written)", v);
    v = g_m->timing.vpos;
    h = g_m->timing.hpos;
    CHECK(exec_at_x(ph, 4) && g_m->timing.vpos == v && g_m->timing.hpos > h, "T-G10: VHPOSW $FFFF moves no counter");
    printf("T-G11 (guard): a memory without a bus keeps VPOSW's placeholder\n");
    setup();
    bus = g_m->memory.bus;
    g_m->memory.bus = NULL;
    (void)am_memory_write16(&g_m->memory, 0x00DFF02Au, 0x8000u);
    g_m->memory.bus = bus;
    CHECK(g_m->timing.lof == 0u, "T-G11: LOF unchanged by a write through a memory with no bus attached");
}

static void t_g9(void)
{
    uint16_t c00;

    printf("T-G9 (guard, CC-18'): a Copper MOVE to $02A is refused; the Copper halts; LOF unchanged\n");
    setup();
    seed16(g_m, 0x7000u, 0x002Au); seed16(g_m, 0x7002u, 0x8000u);   /* MOVE $8000,VPOSW */
    seed16(g_m, 0x7004u, 0x008Eu); seed16(g_m, 0x7006u, 0x1234u);   /* MOVE $1234,DIWSTRT */
    seed16(g_m, 0x7008u, 0xFFFFu); seed16(g_m, 0x700Au, 0xFFFEu);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCL, 0x7000u);
    (void)am_chipset_custom_strobe(&g_m->chipset, (uint8_t)AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN));
    c00 = g_m->chipset.diwstrt;
    (void)elapse(g_m, 2000u);
    CHECK(g_m->timing.lof == 0u, "T-G9: LOF unchanged");
    CHECK(g_m->chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED && g_m->chipset.diwstrt == c00,
          "T-G9: the Copper halted at the refused MOVE (state %u), the next MOVE never ran", g_m->chipset.cop_state);
}

/* ---------------------------------------------------------------- T-G12: the two spellings of the field test */
typedef struct { uint64_t cck; uint16_t hpos, vpos; uint32_t frame; uint8_t lace, lof, ll; int ntsc; } mt_t;

static uint16_t mt_len(const mt_t *t) { return (t->ntsc && t->ll) ? 228u : 227u; }
static uint16_t mt_count(const mt_t *t) { return (uint16_t)((t->ntsc ? 262u : 312u) + t->lof); }

static void mt_tick_old(mt_t *t)   /* the tick before R0565, with A1's wrap rule: == at every CCK */
{
    t->cck++;
    t->hpos++;
    if (t->hpos == mt_len(t)) { t->hpos = 0u; t->ll ^= 1u; t->vpos++; }
    if (t->vpos == mt_count(t)) { t->vpos = 0u; t->frame++; if (t->lace) t->lof ^= 1u; }
}

static void mt_tick_new(mt_t *t)   /* C-IL7: >= at the line wrap */
{
    t->cck++;
    t->hpos++;
    if (t->hpos == mt_len(t)) {
        t->hpos = 0u; t->ll ^= 1u; t->vpos++;
        if (t->vpos >= mt_count(t)) { t->vpos = 0u; t->frame++; if (t->lace) t->lof ^= 1u; }
    }
}

static void t_g12(void)
{
    static const char *names[] = { "LACE 0", "LACE 1", "LACE toggled every field", "LACE changed at random lines" };
    int seq;
    int ntsc;
    unsigned bad = 0u;
    unsigned real_bad = 0u;

    printf("T-G12: the old and new field tests over 10,000 fields of each LACE sequence, PAL and NTSC\n");
    for (ntsc = 0; ntsc < 2; ntsc++) {
        for (seq = 0; seq < 4; seq++) {
            mt_t a, b;
            am_timing_t r;
            uint32_t rng = 12345u + (uint32_t)seq * 7u + (uint32_t)ntsc;
            unsigned mism = 0u;

            memset(&a, 0, sizeof(a));
            a.ntsc = ntsc;
            b = a;
            (void)am_timing_init(&r, ntsc ? AM_TIMING_STANDARD_NTSC : AM_TIMING_STANDARD_PAL);
            while (a.frame < 10000u) {
                uint8_t want = a.lace;

                if (seq == 1) want = 1u;
                if (seq == 2 && a.hpos == 0u && a.vpos == 0u) want = (uint8_t)(a.frame & 1u);
                if (seq == 3 && a.hpos == 0u) { rng = rng * 1103515245u + 12345u; if (((rng >> 16) & 63u) == 0u) want ^= 1u; }
                a.lace = b.lace = want;
                (void)am_timing_set_interlace(&r, want);
                mt_tick_old(&a);
                mt_tick_new(&b);
                (void)am_timing_tick(&r);
                if (a.cck != b.cck || a.hpos != b.hpos || a.vpos != b.vpos || a.frame != b.frame || a.lof != b.lof || a.ll != b.ll) {
                    mism++;
                }
                if (r.cck != b.cck || r.hpos != b.hpos || r.vpos != b.vpos || r.frame != b.frame || r.lof != b.lof
                        || r.long_line != b.ll) {
                    real_bad++;
                }
            }
            printf("      %s %s: %u CCK, %u mismatches\n", ntsc ? "NTSC" : "PAL ", names[seq], (unsigned)a.cck, mism);
            bad += mism;
        }
    }
    CHECK(bad == 0u, "T-G12: the two spellings give identical clocks without a mid-field write (%u mismatches)", bad);
    CHECK(R0565_HAVE_RULES == 0 || real_bad == 0u, "T-G12: and am_timing_tick equals the new spelling at every colour clock (%u)", real_bad);
}

int main(void)
{
    printf("R0565 G - VPOSW bit 15 and the field flop (ADR-0040 A1 / ADR-0025 A1), %s\n", TREE_NAME);
    t_g1_g2();
    t_g3();
    t_g4();
    t_g5();
    t_g6();
    t_g7();
    t_g8_g10_g11();
    t_g9();
    t_g12();
    free(g_m);
    return r0565_finish("test_games_g_vposw");
}
