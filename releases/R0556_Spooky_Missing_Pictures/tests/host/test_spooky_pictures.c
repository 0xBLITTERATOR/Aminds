/*
 * R0556 - Spooky Town's missing pictures (ADR-0036 Amendment A4; ADR-0026
 * Amendment A2 and ADR-0037 Amendment A2; RATIFIED by Francesco
 * 2026-11-08, "R0556: R1 a, R2 a, R3 a, R4 a, R5 a, R6 a»";
 * specs/spooky_pictures.md section 2).
 *
 * ONE SOURCE BUILT TWICE, as R0549's and R0551's run tests are: against
 * aminds_machine (test_spooky_pictures) and, with R0556_TREE_REFERENCE,
 * against aminds_reference (test_spooky_pictures_ref). Both rules must
 * hold in both trees.
 *
 * FAMILY B - D4-A4 (C-BL21 re-decided): in LINE mode pixel 0 is written at
 * BLTDPT, and after every pixel step D takes C's value, so pixel k >= 1 is
 * written at C's address and BLTDPT ends at C's final value.
 *   T-STEEP     the old C-BL21 probe's shape, C and D in separate rasters
 *   T-SHALLOW   SUD = 1, pixel 0 takes no vertical step
 *   T-SING      Spooky Town's mode: ACD, LF $4A, SING
 *   T-READBACK  BLTDPT after the blit = C's final value; a following blit
 *               that does not reload BLTDPT writes there
 *   T-ONEPX     a one-pixel line: the end value (kills MB5, spec 1.1)
 *   T-NOUSEC    USEC = 0, nothing written: the end value (kills MB4)
 *   T-TIMING    the blit's duration does not depend on where D points
 * FAMILY A - D-A2 (CC-14 and C-DN3 re-decided): BPU = 7 in lores; Agnus
 * fetches as for BPU = 4, Denise decodes six planes (5 and 6 from their
 * latches); hires BPU = 7 unchanged.
 *   T-A7-SLOTS, T-A7-KEEP, T-A7-HIRES, T-EDGE-67, T-EDGE-76, T-EDGE-7H
 *   T-HAM7, T-EHB7, T-DPF7, T-HIRES7, T-COLL7
 *
 * Every assertion a mutant must fail is printed "*** <case>" so that
 * mutate_spooky_pictures.sh can match it. The harnesses are restated from
 * tests/machine/test_blitter_line_kickstart.c, test_bitplane_dma.c and
 * test_denise_playfield.c (a release's tests live in its own directory,
 * 2026-09-22); the oracles are the test's own, from the AHRM's text and
 * the ratified rule texts, never from either tree.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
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

/* node001A's maps, transcribed (test_blitter_line_kickstart.c). */
#define USEA  0x0800u
#define USEB  0x0400u
#define USEC  0x0200u
#define USED  0x0100u
#define LINEM 0x0001u
#define SING  0x0002u
#define AUL   0x0004u
#define SUL   0x0008u
#define SUD   0x0010u
#define SIGNF 0x0040u

/* node0022's BPLCON0 map. */
#define BPLCON0_HIRES 0x8000u
#define BPLCON0_HOMOD 0x0800u
#define BPLCON0_DBLPF 0x0400u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_BPLEN  0x0100u
#define DMACON_BLTEN  0x0040u

#define CHIP_BYTES    0x00080000u
#define CHIP_WORDS    (CHIP_BYTES / 2u)
#define COPPER_PARK   0x00002800u
#define LINE_CCK      227u
#define HMAX          240u

/* ------------------------------------------------------------------ *
 * THE TREE SHIM: the reads that differ between the trees
 * ------------------------------------------------------------------ */
#ifdef R0556_TREE_REFERENCE
#define TREE_NAME "the FROZEN REFERENCE tree"
static am_display_line_t line_of(am_machine_t *m)
{
    am_display_line_t l;
    memset(&l, 0, sizeof(l));
    (void)am_chipset_display_line(&m->chipset, &l);
    return l;
}
/* the Reference's CLXDAT, read and cleared through the bus after Denise is
 * synchronised (test_denise_collisions.c's den_sync, then the read) */
static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

static uint16_t clx_read(am_machine_t *m)
{
    (void)am_chipset_denise_sync(&m->chipset);
    return bus_read16(m, 0x00DFF00Eu);
}
#else
#define TREE_NAME "the machine tree"
static am_display_line_t line_of(am_machine_t *m)
{
    am_display_line_t l;
    memset(&l, 0, sizeof(l));
    (void)am_machine_last_row(m, &l);
    return l;
}
/* the machine's Denise collision bits: the machine merges them into CLXDAT
 * only at a step's barrier (ADR-0068 D1, Manifest v2.1 17.6), which this
 * bus-only harness never reaches, so the test takes Denise's accumulated
 * mask itself (am_denise_take_merge, the merge's own reader, every line up
 * to now) after replaying her up to the beam; the take clears it */
static uint16_t clx_read(am_machine_t *m)
{
    am_den_key_t keys[16];

    (void)am_machine_denise_continue(m);
    return am_denise_take_merge(&m->denise, UINT64_MAX, keys);
}
#endif

/* ------------------------------------------------------------------ *
 * Harness
 * ------------------------------------------------------------------ */
static am_machine_t g_m;
static uint16_t g_before[CHIP_WORDS];
static uint16_t g_expect[CHIP_WORDS];
static uint16_t g_after[CHIP_WORDS];

static void wr(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static uint16_t peek(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    (void)am_memory_storage_read16(&m->memory, address, &value);
    return value;
}


static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void snapshot(am_machine_t *m, uint16_t *out)
{
    uint32_t i;

    for (i = 0u; i < CHIP_WORDS; i++) {
        out[i] = peek(m, 2u * i);
    }
}

static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    wr(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    wr(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)COPPER_PARK);
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static int compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    if (am_machine_init(m) != AM_OK) {
        return 0;
    }
    park_the_copper(m);
    wr(m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    return 1;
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

static void set_ptr(am_machine_t *m, uint8_t sel_h, uint8_t sel_l, uint32_t address)
{
    wr(m, sel_h, (uint16_t)((address >> 16) & 0x0007u));
    wr(m, sel_l, (uint16_t)(address & 0xFFFEu));
}

static int finish_blit(am_machine_t *m)
{
    unsigned guard = 0u;

    while (m->chipset.blt_busy != 0u && guard < 400000u) {
        (void)elapse(m, 1u);
        guard++;
    }
    return m->chipset.blt_busy == 0u;
}

static unsigned count_diff_bits(const uint16_t *a, const uint16_t *b, unsigned *words)
{
    uint32_t i;
    unsigned bits = 0u;

    *words = 0u;
    for (i = 0u; i < CHIP_WORDS; i++) {
        uint16_t x = (uint16_t)(a[i] ^ b[i]);

        if (x != 0u) {
            unsigned bit;

            (*words)++;
            for (bit = 0u; bit < 16u; bit++) {
                if ((x >> bit) & 1u) { bits++; }
            }
        }
    }
    return bits;
}

static unsigned changed_words_in(const uint16_t *a, const uint16_t *b, uint32_t base, uint32_t bytes)
{
    uint32_t i;
    unsigned n = 0u;

    for (i = base / 2u; i < (base + bytes) / 2u; i++) {
        if (a[i] != b[i]) { n++; }
    }
    return n;
}

/* node011C's minterm: bit (4a + 2b + c) of LF, per bit position. */
static uint16_t minterm(uint8_t lf, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t d = 0u;
    unsigned bit;

    for (bit = 0u; bit < 16u; bit++) {
        unsigned ab = (unsigned)((a >> bit) & 1u);
        unsigned bb = (unsigned)((b >> bit) & 1u);
        unsigned cb = (unsigned)((c >> bit) & 1u);

        if ((lf >> (4u * ab + 2u * bb + cb)) & 1u) {
            d = (uint16_t)(d | (uint16_t)(1u << bit));
        }
    }
    return d;
}

/* ================================================================== *
 * FAMILY B - the LINE probes (ADR-0036 A4, D4-A4)
 * ================================================================== */
#define PROBE_BUF   0x00010000u      /* the C raster */
#define PROBE_DBUF  0x00012000u      /* a separate D raster: BLTDPT */
#define PROBE_BPR   8u
#define PROBE_ROWS  64u

typedef struct line_prog {
    uint16_t con0, con1, amod, bmod, cmod, dmod, aptl, size, bdat;
    uint32_t cpt, dpt;
    int start, dx, dy;
} line_prog_t;

typedef struct pixel {
    uint32_t addr;      /* C's word address at the pixel's step */
    uint16_t bit;
    int y;              /* row offset from pixel 0 */
} pixel_t;

#define MAX_PIXELS 64

/* Pixel k of the line from the program's registers alone (node0129's 2x
 * triple; the closed form of the accumulator with SIGN = 0 on a zero term,
 * C-BL4): major offset k, minor offset floor((2k dy + dx) / (2 dx)). Also
 * used for k = n, the position C's advance leaves after the last pixel. */
static pixel_t pixel_at(const line_prog_t *p, int k)
{
    pixel_t px;
    int sud = (p->con1 & SUD) != 0u;
    int aul = (p->con1 & AUL) != 0u;
    int sul = (p->con1 & SUL) != 0u;
    int j = (2 * k * p->dy + p->dx) / (2 * p->dx);
    int major = aul ? -k : k;
    int minor = sul ? -j : j;
    int X = sud ? major : minor;
    int Y = sud ? minor : major;
    int xs = p->start + X;
    int wq = (xs >= 0) ? (xs / 16) : -((15 - xs) / 16);
    int bitpos = xs - 16 * wq;

    px.addr = (uint32_t)((int32_t)p->cpt + Y * (int)(int16_t)p->cmod + wq * 2) & 0x0007FFFEu;
    px.bit = (uint16_t)(0x8000u >> bitpos);
    px.y = Y;
    return px;
}

/*
 * The D4-A4 oracle, applied in order to a chip-RAM image: pixel k's word is
 * LF(A = its bit, B = the texture bit replicated (C-BL5), C = the word at
 * C's address for pixel k), written at BLTDPT for k = 0 and at C's address
 * for k >= 1 (A4.2 (b), (c)); under SING only the first pixel of each row
 * is written (node001A; ONEDOT cleared by BLTSIZE and by each vertical
 * step); with USEC clear nothing is written (C-BL23).
 */
static void apply_line_a4(const line_prog_t *p, uint16_t *mem)
{
    int n = (int)((p->size >> 6) & 0x03FFu);
    unsigned bsh = (unsigned)(p->con1 >> 12);
    uint8_t lf = (uint8_t)(p->con0 & 0x00FFu);
    int sing = (p->con1 & SING) != 0u;
    int k;
    int prev_y = 0;

    if ((p->con0 & USEC) == 0u) {
        return;
    }
    for (k = 0; k < n; k++) {
        pixel_t px = pixel_at(p, k);
        uint32_t da = (k == 0) ? (p->dpt & 0x0007FFFEu) : px.addr;
        unsigned tb = (unsigned)((p->bdat >> ((bsh - (unsigned)k) & 15u)) & 1u);
        uint16_t b = tb ? 0xFFFFu : 0x0000u;
        int written = !sing || k == 0 || px.y != prev_y;

        if (written) {
            mem[da / 2u] = minterm(lf, px.bit, b, mem[px.addr / 2u]);
        }
        prev_y = px.y;
    }
}

/* One LINE program in node0129's 2x setup, register by register. */
static void line_setup(am_machine_t *m, line_prog_t *p, int start, uint16_t oct, uint16_t extra_con1,
                       uint16_t channels, uint8_t lf, int dx, int dy, int pixels,
                       uint32_t cpt, uint32_t dpt)
{
    int acc = 4 * dy - 2 * dx;

    memset(p, 0, sizeof(*p));
    p->start = start;
    p->dx = dx;
    p->dy = dy;
    p->con0 = (uint16_t)(((unsigned)start << 12) | channels | lf);
    p->con1 = (uint16_t)(oct | extra_con1 | LINEM | ((acc < 0) ? SIGNF : 0u));
    p->amod = (uint16_t)(4 * (dy - dx));
    p->bmod = (uint16_t)(4 * dy);
    p->cmod = PROBE_BPR;
    p->dmod = 0x0000u;
    p->aptl = (uint16_t)acc;
    p->bdat = 0xFFFFu;
    p->size = (uint16_t)(((unsigned)pixels << 6) | 2u);
    p->cpt = cpt;
    p->dpt = dpt;
    wr(m, AM_CHIPSET_CUSTOM_BLTCON0, p->con0);
    wr(m, AM_CHIPSET_CUSTOM_BLTCON1, p->con1);
    wr(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    wr(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    wr(m, AM_CHIPSET_CUSTOM_BLTAMOD, p->amod);
    wr(m, AM_CHIPSET_CUSTOM_BLTBMOD, p->bmod);
    wr(m, AM_CHIPSET_CUSTOM_BLTCMOD, p->cmod);
    wr(m, AM_CHIPSET_CUSTOM_BLTDMOD, p->dmod);
    wr(m, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0000u);
    wr(m, AM_CHIPSET_CUSTOM_BLTAPTL, p->aptl);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, cpt);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, dpt);
    wr(m, AM_CHIPSET_CUSTOM_BLTBDAT, p->bdat);
    wr(m, AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u);
}

/* The posture: composed, the Copper parked, blitter DMA only; the C raster
 * filled with a row-dependent pattern, the D raster cleared. */
static int line_posture(am_machine_t *m)
{
    uint32_t a;

    if (!compose(m)) {
        return 0;
    }
    wr(m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN));
    for (a = 0u; a < PROBE_BPR * PROBE_ROWS; a += 2u) {
        put(m, PROBE_BUF + a, (uint16_t)(0x0101u * (uint16_t)((a / PROBE_BPR) + 1u)));
        put(m, PROBE_DBUF + a, 0x0000u);
    }
    return 1;
}

/* Runs the programmed blit and compares the whole of chip RAM with the
 * oracle. Returns the number of differing bits; *dwords = changed words of
 * the D raster, *cwords = changed words of the C raster. */
static unsigned run_and_compare(am_machine_t *m, const line_prog_t *p, unsigned *dwords, unsigned *cwords)
{
    unsigned words = 0u;

    snapshot(m, g_before);
    memcpy(g_expect, g_before, sizeof g_expect);
    apply_line_a4(p, g_expect);
    wr(m, AM_CHIPSET_CUSTOM_BLTSIZE, p->size);
    if (!finish_blit(m)) {
        return 99999u;
    }
    snapshot(m, g_after);
    *dwords = changed_words_in(g_before, g_after, PROBE_DBUF, PROBE_BPR * PROBE_ROWS);
    *cwords = changed_words_in(g_before, g_after, PROBE_BUF, PROBE_BPR * PROBE_ROWS);
    return count_diff_bits(g_after, g_expect, &words);
}

/* A D-only AREA blit of one word, LF $FF, BLTDPT NOT reloaded: it writes
 * $FFFF wherever the D pointer stands (A4.2 (d)). Returns that address as
 * observed in memory, or 0xFFFFFFFF if not exactly one word changed. */
static uint32_t follow_with_d_only(am_machine_t *m)
{
    uint32_t i, where = 0xFFFFFFFFu;
    unsigned n = 0u;

    snapshot(m, g_before);
    wr(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    wr(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00FFu));
    wr(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 1u));
    if (!finish_blit(m)) {
        return 0xFFFFFFFFu;
    }
    snapshot(m, g_after);
    for (i = 0u; i < CHIP_WORDS; i++) {
        if (g_before[i] != g_after[i]) {
            n++;
            where = 2u * i;
        }
    }
    return (n == 1u && g_after[where / 2u] == 0xFFFFu) ? where : 0xFFFFFFFFu;
}

static void test_family_b(void)
{
    line_prog_t p;
    unsigned bad, dw = 0u, cw = 0u;
    char msg[512];

    printf("test_family_b (ADR-0036 A4, D4-A4)\n");

    /* ---- T-STEEP: the old C-BL21 probe's shape ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    /* major down, minor left: SUD 0, AUL 0, SUL 1 (F-BL3). */
    line_setup(&g_m, &p, 9, SUL, 0u, USEA | USEC | USED, 0xEAu, 21, 8, 22,
               PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_DBUF + 3u * PROBE_BPR + 2u);
    bad = run_and_compare(&g_m, &p, &dw, &cw);
    snprintf(msg, sizeof msg,
             "*** T-STEEP: a steep 22-pixel line with BLTCPT != BLTDPT writes pixel 0 at BLTDPT "
             "and pixels 1-21 at C's address, each through LF with the C word of its own step - "
             "the whole 512 KB equals the D4-A4 oracle (%u bit(s) differ; D raster %u word(s), "
             "C raster %u word(s) changed)", bad, dw, cw);
    CHECK(bad == 0u, msg);
    CHECK(dw == 1u && g_after[(p.dpt & 0x7FFFEu) / 2u] != g_before[(p.dpt & 0x7FFFEu) / 2u],
          "*** T-STEEP: exactly one word of the D raster changed, the word at BLTDPT (pixel 0)");

    /* ---- T-SHALLOW: SUD 1, pixel 0 takes no vertical step ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    /* major right, minor down: SUD 1, AUL 0, SUL 0; acc = 4*3 - 40 < 0: SIGN set. */
    line_setup(&g_m, &p, 3, SUD, 0u, USEA | USEC | USED, 0xEAu, 20, 3, 21,
               PROBE_BUF + 2u * PROBE_BPR, PROBE_DBUF + 2u * PROBE_BPR);
    bad = run_and_compare(&g_m, &p, &dw, &cw);
    snprintf(msg, sizeof msg,
             "*** T-SHALLOW: a shallow 21-pixel line (SUD = 1, pixel 0 has no vertical step) with "
             "BLTCPT != BLTDPT equals the D4-A4 oracle - D takes C after a horizontal-only step "
             "too (%u bit(s) differ; D raster %u word(s) changed)", bad, dw);
    CHECK(bad == 0u && dw == 1u, msg);

    /* ---- T-SING: Spooky Town's mode ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    line_setup(&g_m, &p, 3, SUD, SING, USEA | USEC | USED, 0x4Au, 20, 5, 21,
               PROBE_BUF + 2u * PROBE_BPR, PROBE_DBUF + 2u * PROBE_BPR);
    bad = run_and_compare(&g_m, &p, &dw, &cw);
    snprintf(msg, sizeof msg,
             "*** T-SING: ACD, LF $4A, SING (the AHRM's fill-outline recipe, Spooky Town's "
             "LINE blits) with a scratch BLTDPT: pixel 0 at BLTDPT, the first pixel of every "
             "later row at C's address, the rest suppressed - equals the oracle (%u bit(s) "
             "differ; D raster %u word(s), C raster %u word(s) changed)", bad, dw, cw);
    CHECK(bad == 0u && dw == 1u && cw >= 1u, msg);

    /* ---- T-READBACK: the end value of a multi-pixel line ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    line_setup(&g_m, &p, 9, SUL, 0u, USEA | USEC | USED, 0xEAu, 21, 8, 22,
               PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_DBUF + 3u * PROBE_BPR + 2u);
    (void)run_and_compare(&g_m, &p, &dw, &cw);
    {
        uint32_t c_final = pixel_at(&p, 22).addr;
        uint32_t d_now = g_m.chipset.blt_pt[3];
        uint32_t c_now = g_m.chipset.blt_pt[2];
        uint32_t where = follow_with_d_only(&g_m);

        snprintf(msg, sizeof msg,
                 "*** T-READBACK: after the line BLTDPT = BLTCPT = C's final value $%05X "
                 "(read: D $%05X, C $%05X), and a D-only blit that does not reload BLTDPT "
                 "writes there (at $%05X) - node0020's pointers 'plus increment and modulo'",
                 (unsigned)c_final, (unsigned)d_now, (unsigned)c_now, (unsigned)where);
        CHECK(d_now == c_final && c_now == c_final && where == c_final, msg);
    }

    /* ---- T-ONEPX: a one-pixel line (spec 1.1: the only read-back that
     * tells MB5 from the rule while the dead D moves are kept) ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    line_setup(&g_m, &p, 9, SUL, 0u, USEA | USEC | USED, 0xEAu, 21, 8, 1,
               PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_DBUF + 3u * PROBE_BPR + 2u);
    bad = run_and_compare(&g_m, &p, &dw, &cw);
    {
        /* SIGN set (acc = 32 - 42 < 0): no minor step; the major step is
         * one row down (SUD 0, AUL 0): C ends at BLTCPT + BLTCMOD. */
        uint32_t c_final = (p.cpt + PROBE_BPR) & 0x7FFFEu;
        uint32_t d_now = g_m.chipset.blt_pt[3];
        uint32_t where = follow_with_d_only(&g_m);

        snprintf(msg, sizeof msg,
                 "*** T-ONEPX: a one-pixel line writes its pixel at BLTDPT only (%u bit(s) "
                 "differ, D raster %u word(s), C raster %u), and D then takes C: BLTDPT ends "
                 "at C's $%05X (read $%05X; the following D-only blit wrote at $%05X), not at "
                 "BLTDPT moved by the step", bad, dw, cw, (unsigned)c_final, (unsigned)d_now,
                 (unsigned)where);
        CHECK(bad == 0u && dw == 1u && cw == 0u && d_now == c_final && where == c_final, msg);
    }

    /* ---- T-NOUSEC: USEC = 0, nothing written, D still takes C ---- */
    CHECK(line_posture(&g_m), "a machine composes");
    line_setup(&g_m, &p, 9, SUL, 0u, USEA | USED, 0xEAu, 21, 8, 22,
               PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_DBUF + 3u * PROBE_BPR + 2u);
    bad = run_and_compare(&g_m, &p, &dw, &cw);
    {
        uint32_t c_final = pixel_at(&p, 22).addr;
        uint32_t d_now = g_m.chipset.blt_pt[3];
        uint32_t where = follow_with_d_only(&g_m);

        snprintf(msg, sizeof msg,
                 "*** T-NOUSEC: a LINE blit with USEC = 0 writes nothing (C-BL23; %u bit(s) "
                 "differ) and still leaves BLTDPT at C's final value $%05X (read $%05X; the "
                 "following D-only blit wrote at $%05X) - the assignment is made after pixels "
                 "not written (A4.2 (a))", bad, (unsigned)c_final, (unsigned)d_now,
                 (unsigned)where);
        CHECK(bad == 0u && d_now == c_final && where == c_final, msg);
    }

    /* ---- T-TIMING: R-B5, the duration does not depend on D ---- */
    {
        uint64_t t_div, t_same, start;

        (void)line_posture(&g_m);
        line_setup(&g_m, &p, 9, SUL, 0u, USEA | USEC | USED, 0xEAu, 21, 8, 22,
                   PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_DBUF + 3u * PROBE_BPR + 2u);
        start = g_m.timing.cck;
        wr(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, p.size);
        (void)finish_blit(&g_m);
        t_div = g_m.timing.cck - start;
        (void)line_posture(&g_m);
        line_setup(&g_m, &p, 9, SUL, 0u, USEA | USEC | USED, 0xEAu, 21, 8, 22,
                   PROBE_BUF + 3u * PROBE_BPR + 2u, PROBE_BUF + 3u * PROBE_BPR + 2u);
        start = g_m.timing.cck;
        wr(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, p.size);
        (void)finish_blit(&g_m);
        t_same = g_m.timing.cck - start;
        snprintf(msg, sizeof msg,
                 "T-TIMING: the steep line lasts %llu colour clocks with BLTCPT != BLTDPT and "
                 "%llu with BLTCPT = BLTDPT - no slot or claim reads the D pointer (A4.7)",
                 (unsigned long long)t_div, (unsigned long long)t_same);
        CHECK(t_div == t_same && t_div > 0u, msg);
    }
}

/* ================================================================== *
 * FAMILY A - Agnus: BPU = 7 lores fetches as BPU = 4 (ADR-0026 A2)
 * ================================================================== */
#define PL_BASE   0x00001000u
#define PL_STRIDE 0x00002000u

typedef struct agnus_run {
    uint8_t claims[HMAX];
    uint8_t moves[HMAX];        /* bit (p-1): plane p's pointer moved by +2 at hpos h */
    uint32_t pt_end[6];
    uint16_t dat_end[6];
    uint16_t len;
} agnus_run_t;

static void agnus_posture(am_machine_t *m, uint16_t bplcon0, uint16_t ddfstrt, uint16_t ddfstop, int16_t mod)
{
    unsigned p;
    uint32_t a;

    (void)compose(m);
    for (p = 0u; p < 6u; p++) {
        for (a = 0u; a < 0x200u; a += 2u) {
            put(m, PL_BASE + p * PL_STRIDE + a, (uint16_t)(((p + 1u) << 12) | (a / 2u) | 0x0100u));
        }
    }
    wr(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    wr(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    wr(m, AM_CHIPSET_CUSTOM_DDFSTRT, ddfstrt);
    wr(m, AM_CHIPSET_CUSTOM_DDFSTOP, ddfstop);
    wr(m, AM_CHIPSET_CUSTOM_BPL1MOD, (uint16_t)mod);
    wr(m, AM_CHIPSET_CUSTOM_BPL2MOD, (uint16_t)mod);
    for (p = 0u; p < 6u; p++) {
        set_ptr(m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + p * 2u),
                (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + p * 2u), PL_BASE + p * PL_STRIDE);
    }
    wr(m, AM_CHIPSET_CUSTOM_BPL5DAT, 0x7777u);
    wr(m, AM_CHIPSET_CUSTOM_BPL6DAT, 0xCCCCu);
    wr(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    wr(m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
}

/* One line from hpos 0, clock by clock; at the clock whose hpos is
 * `edge_at` (after it has been ticked) BPLCON0 := edge_value (edge_at 0:
 * no edge). */
static int agnus_line(am_machine_t *m, agnus_run_t *r, uint16_t edge_at, uint16_t edge_value)
{
    uint16_t i;
    unsigned p;

    memset(r, 0, sizeof(*r));
    if (am_timing_line_length(&m->timing, &r->len) != AM_OK || r->len > HMAX) {
        return 0;
    }
    if (!drive_to_hpos(m, 0u)) {
        return 0;
    }
    for (i = 1u; i < r->len; i++) {
        uint32_t before[6];

        memcpy(before, m->chipset.bpl_pt, sizeof(before));
        if (!elapse(m, 1u)) {
            return 0;
        }
        r->claims[m->timing.hpos] = (uint8_t)(am_chipset_bitplane_claims(&m->chipset) ? 1 : 0);
        for (p = 0u; p < 6u; p++) {
            if (m->chipset.bpl_pt[p] == ((before[p] + 2u) & 0x7FFFEu)) {
                r->moves[m->timing.hpos] = (uint8_t)(r->moves[m->timing.hpos] | (1u << p));
            }
        }
        if (edge_at != 0u && m->timing.hpos == edge_at) {
            wr(m, AM_CHIPSET_CUSTOM_BPLCON0, edge_value);
        }
    }
    memcpy(r->pt_end, m->chipset.bpl_pt, sizeof(r->pt_end));
    memcpy(r->dat_end, m->chipset.bpl_dat, sizeof(r->dat_end));
    return 1;
}

static unsigned count_set(const uint8_t *v, uint16_t len, int parity)
{
    uint16_t h;
    unsigned n = 0u;

    for (h = 0u; h < len; h++) {
        if (v[h] != 0u && (parity < 0 || (int)(h & 1u) == parity)) { n++; }
    }
    return n;
}

static agnus_run_t g_r4, g_r6, g_r7, g_rx;

/*
 * THE EDGES' ORACLE, the test's own (Gate 3 fix, recorded): the pointer a
 * lores line with DDF $38/$D0 moves at hpos h when Agnus fetches n planes -
 * Figure 6-11's cells (F-BP12) [-,4,6,2,-,3,5,1] from the window's start
 * $38 to its end $38 + 20 units x 8 = $D8 (test_bitplane_dma.c's
 * expected_plane and ddf_end). The first form read the expectation from
 * the tree's own pure BPU 4 and BPU 6 runs, which a mutant that corrupts
 * the pure runs too (MA6, a per-line latch) passed unseen.
 */
static uint8_t lores_move(uint16_t h, unsigned n)
{
    static const uint8_t k_lores_cells[8] = { 0u, 4u, 6u, 2u, 0u, 3u, 5u, 1u };
    uint8_t plane;

    if (h < 0x38u || h >= 0x38u + 160u) {
        return 0u;
    }
    plane = k_lores_cells[(h - 0x38u) & 7u];
    return (uint8_t)((plane != 0u && plane <= n) ? (1u << (plane - 1u)) : 0u);
}

static void test_family_a_agnus(void)
{
    char msg[512];
    unsigned p;
    int same, ok;
    uint16_t h;
    const uint16_t X = (uint16_t)(0x38u + 8u * 5u + 3u);

    printf("test_family_a_agnus (ADR-0026 A2, CC-14 rewritten)\n");

    /* ---- T-A7-SLOTS ---- */
    agnus_posture(&g_m, BPU(4), 0x0038u, 0x00D0u, 8);
    ok = agnus_line(&g_m, &g_r4, 0u, 0u);
    agnus_posture(&g_m, BPU(7), 0x0038u, 0x00D0u, 8);
    ok = ok && agnus_line(&g_m, &g_r7, 0u, 0u);
    CHECK(ok, "two lines scanned (BPU 4 and lores BPU 7)");
    same = memcmp(g_r4.claims, g_r7.claims, sizeof g_r4.claims) == 0
        && memcmp(g_r4.moves, g_r7.moves, sizeof g_r4.moves) == 0;
    snprintf(msg, sizeof msg,
             "*** T-A7-SLOTS: lores BPU = 7 claims exactly BPU = 4's slots, clock for clock "
             "(%u claims, %u of them even; BPU 4: %u), and moves the same pointers",
             count_set(g_r7.claims, g_r7.len, -1), count_set(g_r7.claims, g_r7.len, 0),
             count_set(g_r4.claims, g_r4.len, -1));
    CHECK(same && count_set(g_r7.claims, g_r7.len, -1) == 80u && count_set(g_r7.claims, g_r7.len, 0) == 0u, msg);
    ok = 1;
    for (p = 0u; p < 4u; p++) {
        if (g_r7.pt_end[p] != g_r4.pt_end[p] || g_r7.pt_end[p] != PL_BASE + p * PL_STRIDE + 40u + 8u) { ok = 0; }
    }
    CHECK(ok, "*** T-A7-SLOTS: planes 1-4 end 20 words plus the modulo (8) on, as BPU = 4's");
    snprintf(msg, sizeof msg,
             "*** T-A7-SLOTS: planes 5 and 6 take no slot, no increment and no modulo - their "
             "pointers end where they began ($%05X, $%05X)",
             (unsigned)g_r7.pt_end[4], (unsigned)g_r7.pt_end[5]);
    CHECK(g_r7.pt_end[4] == PL_BASE + 4u * PL_STRIDE && g_r7.pt_end[5] == PL_BASE + 5u * PL_STRIDE, msg);
    snprintf(msg, sizeof msg,
             "*** T-A7-SLOTS: BPL1DAT took plane 1's words (last $%04X, as BPU 4's $%04X) while "
             "BPL5DAT and BPL6DAT keep the CPU's $7777 and $CCCC (read $%04X, $%04X)",
             g_r7.dat_end[0], g_r4.dat_end[0], g_r7.dat_end[4], g_r7.dat_end[5]);
    CHECK(g_r7.dat_end[0] != 0u && g_r7.dat_end[0] == g_r4.dat_end[0]
          && g_r7.dat_end[4] == 0x7777u && g_r7.dat_end[5] == 0xCCCCu, msg);

    /* ---- T-A7-KEEP ---- */
    agnus_posture(&g_m, BPU(6), 0x0038u, 0x00D0u, 0);
    ok = agnus_line(&g_m, &g_r6, 0u, 0u);
    wr(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(7));
    ok = ok && agnus_line(&g_m, &g_rx, 0u, 0u);
    snprintf(msg, sizeof msg,
             "*** T-A7-KEEP: after a BPU = 6 line, a lores BPU = 7 line leaves BPL5DAT and "
             "BPL6DAT at the last words DMA fetched ($%04X, $%04X; after: $%04X, $%04X) - "
             "'as last written by any writer'",
             g_r6.dat_end[4], g_r6.dat_end[5], g_rx.dat_end[4], g_rx.dat_end[5]);
    CHECK(ok && g_r6.dat_end[4] != 0x7777u && g_rx.dat_end[4] == g_r6.dat_end[4]
          && g_rx.dat_end[5] == g_r6.dat_end[5], msg);

    /* ---- T-A7-HIRES ---- */
    agnus_posture(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(7)), 0x003Cu, 0x00D4u, 8);
    ok = agnus_line(&g_m, &g_rx, 0u, 0u);
    same = 1;
    for (p = 0u; p < 6u; p++) {
        if (g_rx.pt_end[p] != PL_BASE + p * PL_STRIDE) { same = 0; }
    }
    snprintf(msg, sizeof msg,
             "*** T-A7-HIRES: hires BPU = 7 still claims nothing (%u claims), moves no pointer "
             "and writes no latch (CC-14 kept in hires)", count_set(g_rx.claims, g_rx.len, -1));
    CHECK(ok && same && count_set(g_rx.claims, g_rx.len, -1) == 0u && g_rx.dat_end[0] == 0u
          && g_rx.dat_end[4] == 0x7777u, msg);

    /* the pure runs the edges are read against: BPU 4 and BPU 6, modulos 0 */
    agnus_posture(&g_m, BPU(4), 0x0038u, 0x00D0u, 0);
    ok = agnus_line(&g_m, &g_r4, 0u, 0u);
    agnus_posture(&g_m, BPU(6), 0x0038u, 0x00D0u, 0);
    ok = ok && agnus_line(&g_m, &g_r6, 0u, 0u);
    same = 1;
    for (h = 0u; h < g_r6.len; h++) {
        if (g_r4.moves[h] != lores_move(h, 4u) || g_r6.moves[h] != lores_move(h, 6u)) { same = 0; }
    }
    CHECK(ok && same && count_set(g_r6.moves, g_r6.len, -1) == 120u,
          "the pure BPU 4 and BPU 6 lines move exactly as Figure 6-11's cells say (120 moves at BPU 6)");

    /* ---- T-EDGE-67 ---- */
    agnus_posture(&g_m, BPU(6), 0x0038u, 0x00D0u, 0);
    ok = agnus_line(&g_m, &g_rx, X, BPU(7));
    same = 1;
    for (h = 0u; h < g_rx.len; h++) {
        if (g_rx.moves[h] != ((h <= X) ? lores_move(h, 6u) : lores_move(h, 4u))) { same = 0; }
    }
    CHECK(ok && same,
          "*** T-EDGE-67: lores 6 -> 7 mid-line: up to the write the line moves as BPU 6, from "
          "the next slot as BPU 4 - planes 5 and 6 stop, 1-4 continue");

    /* ---- T-EDGE-76 ---- */
    agnus_posture(&g_m, BPU(7), 0x0038u, 0x00D0u, 0);
    ok = agnus_line(&g_m, &g_rx, X, BPU(6));
    same = 1;
    for (h = 0u; h < g_rx.len; h++) {
        if (g_rx.moves[h] != ((h <= X) ? lores_move(h, 4u) : lores_move(h, 6u))) { same = 0; }
    }
    CHECK(ok && same,
          "*** T-EDGE-76: lores 7 -> 6 mid-line: up to the write as BPU 4, from the next slot "
          "as BPU 6 - planes 5 and 6 start");

    /* ---- T-EDGE-7H ---- */
    agnus_posture(&g_m, BPU(7), 0x0038u, 0x00D0u, 0);
    ok = agnus_line(&g_m, &g_rx, X, (uint16_t)(BPLCON0_HIRES | BPU(7)));
    same = 1;
    for (h = 0u; h < g_rx.len; h++) {
        if (g_rx.moves[h] != ((h <= X) ? lores_move(h, 4u) : 0u)) { same = 0; }
    }
    CHECK(ok && same,
          "*** T-EDGE-7H: lores 7 -> hires 7 mid-line: up to the write as BPU 4, then not one "
          "pointer moves - every plane stops at the next slot");
}

/* ================================================================== *
 * FAMILY A - Denise: BPU = 7 lores decodes six planes (ADR-0037 A2)
 * ================================================================== */
#define LOAD_HPOS          40u
#define LOAD_FIRST_PERIOD  (4u * (LOAD_HPOS + 1u) + 6u)   /* 170 */
#define BPLCON2_PF2PRI     0x0040u

static int stage(am_machine_t *m, uint16_t bplcon0)
{
    if (!compose(m)) {
        return 0;
    }
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"): was DIWSTRT
     * $0000. HSTART 0 never matches Denise's counter (2..455), so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it
     * WIDE OPEN: on every line the gate's clear and the HSTART match fall on the same position, the clear first, so every period
     * from the first match on is in window (HSTOP 511 never matches). */
    wr(m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    wr(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    wr(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    return finish_line(m);
}

static void set_colours(am_machine_t *m)
{
    unsigned i;

    for (i = 0u; i < 32u; i++) {
        wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i), (uint16_t)(0x0800u | (i << 4) | (i & 7u)));
    }
}

static uint16_t colour_of(unsigned i)
{
    return (uint16_t)(0x0800u | (i << 4) | (i & 7u));
}

static int probe(am_machine_t *m, const uint16_t w[6], am_display_line_t *out)
{
    if (!drive_to_hpos(m, (uint16_t)LOAD_HPOS)) {
        return 0;
    }
    wr(m, AM_CHIPSET_CUSTOM_BPL2DAT, w[1]);
    wr(m, AM_CHIPSET_CUSTOM_BPL3DAT, w[2]);
    wr(m, AM_CHIPSET_CUSTOM_BPL4DAT, w[3]);
    wr(m, AM_CHIPSET_CUSTOM_BPL5DAT, w[4]);
    wr(m, AM_CHIPSET_CUSTOM_BPL6DAT, w[5]);
    wr(m, AM_CHIPSET_CUSTOM_BPL1DAT, w[0]);     /* the trigger, last (node0023) */
    if (!finish_line(m)) {
        return 0;
    }
    *out = line_of(m);
    return 1;
}

static unsigned code_at(const uint16_t w[6], unsigned k)
{
    unsigned i, c = 0u;

    for (i = 0u; i < 6u; i++) {
        c |= (unsigned)((w[i] >> (15u - k)) & 1u) << i;
    }
    return c;
}

/* Every lores pixel k (both periods) of the word equals want[k], and the
 * planar code equals the six planes' bits. */
static int pixels_equal(const am_display_line_t *l, const uint16_t w[6], const uint16_t want[16], unsigned *first_bad)
{
    unsigned k;

    for (k = 0u; k < 16u; k++) {
        unsigned q = LOAD_FIRST_PERIOD + 2u * k;

        if (l->colour[q] != want[k] || l->colour[q + 1u] != want[k]
                || l->code[q] != code_at(w, k) || l->code[q + 1u] != code_at(w, k)) {
            *first_bad = k;
            return 0;
        }
    }
    return 1;
}

static void test_family_a_denise(void)
{
    am_display_line_t line;
    uint16_t want[16];
    unsigned k, bad = 99u;
    int ok;
    char msg[512];

    printf("test_family_a_denise (ADR-0037 A2, C-DN3 rewritten)\n");

    /* ---- T-HAM7: Spooky Town's pair, $7777 / $CCCC ---- */
    {
        static const uint16_t w[6] = { 0xAAAAu, 0xCCCCu, 0xF0F0u, 0xFF00u, 0x7777u, 0xCCCCu };
        uint16_t hold;

        CHECK(stage(&g_m, (uint16_t)(BPU(7) | BPLCON0_HOMOD)), "a machine composes with lores BPU 7 and HOMOD");
        set_colours(&g_m);
        CHECK(finish_line(&g_m), "one settling line passes");
        CHECK(probe(&g_m, w, &line), "the six latches loaded, BPL5DAT $7777 and BPL6DAT $CCCC by the CPU");
        /* Table 3-19 from the held colour; before the word the serializers
         * emit code 0, ctrl 00 data 0: COLOR00. */
        hold = colour_of(0u);
        for (k = 0u; k < 16u; k++) {
            unsigned c = code_at(w, k);
            unsigned ctrl = ((c >> 5) & 1u) << 1 | ((c >> 4) & 1u);
            uint16_t data = (uint16_t)(c & 0x0Fu);

            switch (ctrl) {
            case 0u: hold = colour_of(data); break;
            case 1u: hold = (uint16_t)((hold & 0x0FF0u) | data); break;
            case 2u: hold = (uint16_t)((hold & 0x00FFu) | (uint16_t)(data << 8)); break;
            default: hold = (uint16_t)((hold & 0x0F0Fu) | (uint16_t)(data << 4)); break;
            }
            want[k] = hold;
        }
        ok = pixels_equal(&line, w, want, &bad);
        snprintf(msg, sizeof msg,
                 "*** T-HAM7: lores BPU = 7 with HOMOD is hold-and-modify over six planes: with "
                 "BPL5DAT $7777 and BPL6DAT $CCCC the control codes run R, G, B, B and every "
                 "pixel equals Table 3-19's colour from the held one (first bad pixel %u)", bad);
        CHECK(ok, msg);
    }

    /* ---- T-EHB7 ---- */
    {
        static const uint16_t w[6] = { 0xAAAAu, 0xCCCCu, 0xF0F0u, 0xFF00u, 0x0F0Fu, 0x3333u };

        CHECK(stage(&g_m, BPU(7)), "a machine composes with lores BPU 7");
        set_colours(&g_m);
        CHECK(finish_line(&g_m), "one settling line passes");
        CHECK(probe(&g_m, w, &line), "the six latches loaded");
        for (k = 0u; k < 16u; k++) {
            unsigned c = code_at(w, k);
            uint16_t rgb = colour_of(c & 31u);

            if ((c >> 5) & 1u) { rgb = (uint16_t)((rgb >> 1) & 0x0777u); }
            want[k] = rgb;
        }
        bad = 99u;
        ok = pixels_equal(&line, w, want, &bad);
        snprintf(msg, sizeof msg,
                 "*** T-EHB7: lores BPU = 7 with HOMOD = 0 is extra half-brite (node0098): "
                 "COLOR[code & 31], halved where plane 6 is set (first bad pixel %u)", bad);
        CHECK(ok, msg);
    }

    /* ---- T-DPF7 ---- */
    {
        static const uint16_t w[6] = { 0x0000u, 0x0000u, 0x0000u, 0x0000u, 0xFF00u, 0xF0F0u };

        CHECK(stage(&g_m, (uint16_t)(BPU(7) | BPLCON0_DBLPF)), "a machine composes with lores BPU 7 and DBLPF");
        set_colours(&g_m);
        wr(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, 0x0000u);
        CHECK(finish_line(&g_m), "one settling line passes");
        CHECK(probe(&g_m, w, &line), "the six latches loaded");
        for (k = 0u; k < 16u; k++) {
            unsigned c = code_at(w, k);
            unsigned pf1 = (c & 1u) | (((c >> 2) & 1u) << 1) | (((c >> 4) & 1u) << 2);
            unsigned pf2 = ((c >> 1) & 1u) | (((c >> 3) & 1u) << 1) | (((c >> 5) & 1u) << 2);

            want[k] = (pf1 != 0u) ? colour_of(pf1) : ((pf2 != 0u) ? colour_of(8u + pf2) : colour_of(0u));
        }
        bad = 99u;
        ok = pixels_equal(&line, w, want, &bad);
        snprintf(msg, sizeof msg,
                 "*** T-DPF7: lores BPU = 7 with DBLPF is dual playfield over six planes "
                 "(Tables 3-10/3-11): plane 5 alone gives PF1 code 4 (COLOR04), plane 6 alone "
                 "PF2 code 4 (COLOR12), PF1 in front (first bad pixel %u)", bad);
        CHECK(ok, msg);
    }

    /* ---- T-HIRES7 ---- */
    {
        static const uint16_t w[6] = { 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu, 0xFFFFu };
        unsigned i;

        ok = 1;
        CHECK(stage(&g_m, (uint16_t)(BPU(7) | BPLCON0_HIRES)), "a machine composes with hires BPU 7");
        set_colours(&g_m);
        CHECK(finish_line(&g_m), "one settling line passes");
        CHECK(probe(&g_m, w, &line), "the six latches loaded with $FFFF");
        for (i = 0u; i < line.units; i++) {
            if (line.colour[i] != colour_of(0u) || line.code[i] != 0u) { ok = 0; }
        }
        CHECK(ok, "T-HIRES7: hires BPU = 7 still masks every plane: COLOR00 and code 0 across the line");
    }

    /* ---- T-COLL7 ---- */
    {
        static const uint16_t w[6] = { 0u, 0u, 0u, 0u, 0x7777u, 0xCCCCu };
        static const uint16_t w0[6] = { 0u, 0u, 0u, 0u, 0x7777u, 0x0000u };
        const uint16_t clxcon = (uint16_t)((1u << (6u + 4u)) | (1u << (6u + 5u)) | (1u << 4) | (1u << 5));
        uint16_t c7, c6, c7z;

        (void)stage(&g_m, BPU(7));
        wr(&g_m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
        (void)finish_line(&g_m);
        (void)clx_read(&g_m);                  /* CLXDAT cleared by the read */
        (void)probe(&g_m, w, &line);
        c7 = clx_read(&g_m);
        (void)stage(&g_m, BPU(6));
        wr(&g_m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
        (void)finish_line(&g_m);
        (void)clx_read(&g_m);
        (void)probe(&g_m, w, &line);
        c6 = clx_read(&g_m);
        (void)stage(&g_m, BPU(7));
        wr(&g_m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
        (void)finish_line(&g_m);
        (void)clx_read(&g_m);
        (void)probe(&g_m, w0, &line);
        c7z = clx_read(&g_m);
        snprintf(msg, sizeof msg,
                 "*** T-COLL7: with CLXCON enabling and matching planes 5 and 6 only, lores BPU = 7 "
                 "sets CLXDAT bit 0 (even planes against odd) where both latches have a bit, as "
                 "BPU = 6 does (CLXDAT $%04X; BPU 6: $%04X), and not with plane 6 clear ($%04X) - "
                 "C-CX6 annotated: planes 5 and 6 are within the shown count",
                 c7, c6, c7z);
        CHECK((c7 & 1u) != 0u && (c6 & 1u) != 0u && (c7z & 1u) == 0u, msg);
    }
}

int main(void)
{
    printf("test_spooky_pictures (R0556, ADR-0036 A4, ADR-0026 A2, ADR-0037 A2) - %s\n", TREE_NAME);
    test_family_b();
    test_family_a_agnus();
    test_family_a_denise();
    printf("\n%d checks, %d failure(s)\n", g_checks, g_failures);
    if (g_failures == 0) {
        printf("RESULT: ALL CHECKS PASSED\n");
        return 0;
    }
    printf("RESULT: %d CHECK(S) FAILED\n", g_failures);
    return 1;
}
