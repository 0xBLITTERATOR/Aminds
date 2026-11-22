/*
 * test_bitplane_dma.c
 *
 * Host-Side Automated Validation for R0410 - Custom Chipset: BITPLANE
 * DMA (ADR-0026 revision 4, four Gate 2 attempts). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file here.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0410_Bitplane_DMA/specs/bitplane_dma_implementation.md
 * (S-1..S-8) and the design document
 * releases/R0410_Bitplane_DMA/docs/bitplane_dma_design.md Sec 7, whose
 * TEN groups are the ten groups below. The file did not compile until
 * the twenty-five register selects, the eleven new chipset fields,
 * am_chipset_bitplane_claims, the threaded storage argument and the
 * trace record's steal_wait field existed, which is the point.
 *
 * WHAT IS UNDER TEST, and what deliberately is not. There was no Denise
 * when this file was written: R0410's observable is THE ARBITER AND THE
 * REGISTERS, not pixels (ADR-0026 Context), and that is still what this
 * file asserts. The pixels arrived at R0427 (ADR-0037) and are
 * tests/machine/test_denise_playfield.c's, not this file's. So every
 * assertion below is about one of
 *
 *   which colour clocks Agnus CLAIMS      (bpl_claimed, and the CPU
 *                                          wait patterns that follow)
 *   where the six pointers END UP         (increment, modulo, 18-bit mask)
 *   what lands in the six BPLxDAT latches
 *   what the bus TRACE says about the two kinds of wait
 *
 * THE TWO WRITE PATHS THIS FILE USES, and why both:
 *
 *   reg_write()  - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a register can be changed at an exactly
 *                  known colour clock. Every mid-line edge case below
 *                  (the enables, a DDFSTOP moved behind hpos) needs
 *                  that precision, and a bus write - which is
 *                  ARBITRATED and moves the beam by an amount that
 *                  depends on the very theft under test - could not
 *                  give it.
 *   bus_write16()- am_memory_write16 through $DFF000, the historically
 *                  faithful path. Group 9 drives the DECODE with it,
 *                  including the long-word pointer idiom, and asserts
 *                  the two paths agree.
 *
 * THE DDF ORACLE IS THE TEST'S OWN. ddf_units() below transcribes the
 * design's Sec 4 rule - F-BP8's hardware mask, F-BP9's hardware clamp,
 * F-BP2's 8-CCK lores / 4-CCK hires units, R0465's round-up of the stop
 * to the DDFSTRT-anchored 8-CCK block (ADR-0026 Amendment A1, RATIFIED
 * 2026-09-17) and the hires "+1 unit suppressed past $D8" - and group 5
 * checks it against the SEVEN CASES of the design's own table before
 * using it anywhere else. A test that took its expectation from
 * am_chipset.c would prove nothing.
 *
 * THOSE SEVEN ARE NOT SEVEN PRINTED FIGURES, and this file used to say
 * they were (corrected at R0465's Gate 3, from A1.3.3's own table):
 * FOUR are printed by the AHRM, TWO are derived from what it prints
 * (node0089 prints the register and no count; node008C prints neither),
 * and ONE - hires $3C/$D0 - the manual never prints at all. That
 * seventh is I-8, an INTERPRETATION with a hardware trigger, and it is
 * the one figure R0465 moved.
 *
 * THE SEQUENCING RULE test_agnus_skeleton.c states is obeyed here too:
 * a bus access and the counters an expectation is built from never
 * appear as the two operands of one expression, because C leaves their
 * evaluation order unspecified and the access itself moves the
 * counters. Everything is read into a named local first.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own), and one
 * property of it is used deliberately: every PAL line is 227 CCK
 * (70,824 / 312 exactly), so a line scan needs no long-line case and
 * H-1's NTSC phase is never touched.
 *
 * NO ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are CPU-only
 * and never touch $DFF000 or Agnus. Disclosed per R0402 S-6's
 * precedent - the evidence below is purpose-built assertions against
 * the quoted AHRM nodes of the release's own research record
 * F-BP1..F-BP13.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* R0518 (ADR-0066 R-DN2): the Denise image is replayed from the line record,
 * so a read of it from outside the model goes through the test-only
 * continuation first - the same discipline R0446's synced() view had. */
static const am_denise_t *den(am_machine_t *m)
{
    (void)am_machine_denise_continue(m);
    return &m->denise;
}


static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* ------------------------------------------------------------------ *
 * The claimed addresses this release adds (ADR-0026 Decision 1), and
 * the bits its gates read. Spelled as literals: a test that imports
 * its oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_DIWSTRT   0x00DFF08Eu
#define REG_DIWSTOP   0x00DFF090u
#define REG_DDFSTRT   0x00DFF092u
#define REG_DDFSTOP   0x00DFF094u
#define REG_DMACON    0x00DFF096u
#define REG_BPLCON0   0x00DFF100u
#define REG_BPL1MOD   0x00DFF108u
#define REG_BPL2MOD   0x00DFF10Au
#define REG_BPLPTH(n) (0x00DFF0E0u + ((uint32_t)(n) * 4u))   /* n = 0..5 */
#define REG_BPLPTL(n) (0x00DFF0E2u + ((uint32_t)(n) * 4u))
#define REG_BPLDAT(n) (0x00DFF110u + ((uint32_t)(n) * 2u))
#define REG_BPLCON1   0x00DFF102u   /* Denise's; CLAIMED at R0427 (ADR-0037 D2) */
#define REG_BPLCON2   0x00DFF104u   /* Denise's; CLAIMED at R0427 (ADR-0037 D2) */

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u       /* F-AG5 Table 7-6 bit 9 */
#define DMACON_BPLEN  0x0100u       /* F-AG5 Table 7-6 bit 8 */
#define BPLCON0_HIRES 0x8000u       /* F-BP1 bit 15 */
#define BPU(n)        ((uint16_t)((uint16_t)(n) << 12))  /* F-BP4 bits 14-12 */

/* The 18-bit word pointer's live field: bits 18:1, bit 0 forced 0
 * (ADR-0026 D1 - 2^18 words IS the 512 KB chip space, exactly). */
#define PT_MASK       0x0007FFFEu

/* A chip-RAM address the CPU probes with; deliberately far from every
 * bitplane pointer used below. */
#define CHIP_PROBE    0x00040000u

/* PAL's line is 227 CCK, so 256 entries always cover one line. */
#define HMAX 256

/* ------------------------------------------------------------------ *
 * Bus-path and register helpers
 * ------------------------------------------------------------------ */

static void reg_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static am_status_t bus_write16(am_machine_t *m, uint32_t address, uint16_t value)
{
    return am_memory_write16(&m->memory, address, value);
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;   /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

/*
 * Machine time is advanced ONLY through the bus (ADR-0013 Decision 1 /
 * 3(d)); nothing here writes timing.hpos or timing.vpos. One colour
 * clock at a time, so no assertion rests on arithmetic over line
 * lengths - the loop stops when the beam is where the test wants it.
 */
static int drive_to(am_machine_t *m, uint16_t vpos, uint16_t hpos)
{
    uint32_t guard = 2u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.vpos == vpos && m->timing.hpos == hpos) {
            return 1;
        }
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
    }
    return 0;
}

static int drive_to_hpos(am_machine_t *m, uint16_t hpos)
{
    uint32_t guard = 2u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.hpos == hpos) {
            return 1;
        }
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
    }
    return 0;
}

/*
 * One whole line's claim map, indexed by hpos: claims[h] is what
 * am_chipset_bitplane_claims said at the colour clock whose hpos was h.
 * The scan starts standing ON hpos 0 - the line wrap - and walks to the
 * last CCK of the same line.
 */
static int scan_line(am_machine_t *m, uint8_t *claims, uint16_t *out_len)
{
    uint16_t len = 0u;
    uint16_t i;

    if (am_timing_line_length(&m->timing, &len) != AM_OK) {
        return 0;
    }
    if (!drive_to_hpos(m, 0u)) {
        return 0;
    }
    memset(claims, 0, HMAX);
    claims[0] = (uint8_t)(am_chipset_bitplane_claims(&m->chipset) ? 1 : 0);
    for (i = 1u; i < len; i++) {
        if (am_bus_elapse(&m->bus, 1u, &m->memory) != AM_OK) {
            return 0;
        }
        claims[m->timing.hpos] =
            (uint8_t)(am_chipset_bitplane_claims(&m->chipset) ? 1 : 0);
    }
    *out_len = len;
    return 1;
}

static uint16_t count_claims(const uint8_t *claims, uint16_t len, int parity)
{
    uint16_t h;
    uint16_t n = 0u;

    for (h = 0u; h < len; h++) {
        if (claims[h] == 0u) {
            continue;
        }
        if (parity < 0 || (int)(h & 1u) == parity) {
            n++;
        }
    }
    return n;
}

/* ------------------------------------------------------------------ *
 * THE TEST'S OWN DDF ORACLE - the design's Sec 4 rule, transcribed.
 *
 *   mask   lores & $F8, hires & $FC              (F-BP8, HARDWARE)
 *   clamp  start >= $18, stop <= $D8             (F-BP9, HARDWARE)
 *   unit   8 CCK lores, 4 CCK hires              (F-BP2)
 *   round  the masked-clamped stop is rounded UP to the DDFSTRT-
 *          anchored 8-CCK block grid - to start + ceil((stop-start)/8)
 *          * 8 - UNLESS the rounded stop would pass the $D8 clamp, in
 *          which case the stop stands unrounded (ADR-0026 Amendment
 *          A1, R0465, RATIFIED 2026-09-17; the interpretation is I-8)
 *   units  anchored at the masked-clamped start; the last one starts
 *          AT that (possibly rounded) stop, PLUS - hires only - one
 *          further unit, suppressed when it would start past the $D8
 *          clamp (F-BP9's "only one word is fetched at this limit",
 *          mechanical rather than a named exception)
 *
 * THE ORDER IS PART OF THE RULE: the CC-15 inverted-window return comes
 * FIRST, and the rounding never runs on an inverted window - rounding
 * one would pull it back into validity and claim colour clocks CC-15
 * says it must not. The hires case below asserts exactly that.
 *
 * IN LORES THE ROUNDING IS A PROVABLE NO-OP - $F8 makes the span a
 * multiple of 8 and both clamp bounds are multiples of 8 - which is why
 * it is written without a `hires` test in either the model or here.
 *
 * Two properties the design states and this transcription inherits:
 * the EVEN ANCHOR (mask and clamp both yield even values, so cell
 * parity == hpos parity) and NO TRUNCATION (both clamp bounds are
 * multiples of 8, so stop - start is always an exact multiple of the
 * unit).
 * ------------------------------------------------------------------ */
static uint16_t ddf_start(int hires, uint16_t ddfstrt)
{
    uint16_t s = (uint16_t)(ddfstrt & (hires ? 0x00FCu : 0x00F8u));

    return (s < 0x18u) ? 0x18u : s;
}

static uint16_t ddf_stop(int hires, uint16_t ddfstop)
{
    uint16_t s = (uint16_t)(ddfstop & (hires ? 0x00FCu : 0x00F8u));

    return (s > 0x00D8u) ? 0x00D8u : s;
}

static uint16_t ddf_units(int hires, uint16_t ddfstrt, uint16_t ddfstop)
{
    uint16_t unit = hires ? 4u : 8u;
    uint16_t start = ddf_start(hires, ddfstrt);
    uint16_t stop = ddf_stop(hires, ddfstop);
    uint16_t clamped_stop = stop;   /* R0565 ADR-0026 A3: the oracle keeps the clamped stop, as the engine does */
    uint16_t rounded;
    uint16_t n;

    if (stop < start) {
        return 0u;   /* CC-15: a window inverted AFTER the clamp claims nothing */
    }
    /* A1's round-up, AFTER the CC-15 return and never before it. */
    rounded = (uint16_t)(start + (((stop - start) + 7u) & 0xFFF8u));
    if (rounded <= 0x00D8u) {
        stop = rounded;
    }
    n = (uint16_t)(((stop - start) / unit) + 1u);
    /* R0565 ADR-0026 A3 (RATIFIED 2026-11-22, his Q4 a): amended where it
     * lives - the further hires unit is also fetched at a masked-clamped
     * stop of $D8 (node0072's formula). Was: `<= 0x00D8u` alone. ddf_end
     * follows, deriving from this count. */
    if (hires && ((uint16_t)(stop + unit) <= 0x00D8u || clamped_stop == 0x00D8u)) {
        n = (uint16_t)(n + 1u);
    }
    return n;
}

/*
 * One past the last CCK the window covers. It DERIVES from ddf_units,
 * so A1's round-up reaches it for free - which is the reason the figure
 * and the oracle had to move together (A1.5): groups 1 and 3 build
 * their expected slot maps from this function, and had only :949's
 * figure changed, group 5 would have failed against this file's own
 * arithmetic. The windows those two groups use - lores $38/$D0 and
 * hires $3C/$D4 - have spans 0 mod 8, so their ends do not move.
 */
static uint16_t ddf_end(int hires, uint16_t ddfstrt, uint16_t ddfstop)
{
    uint16_t unit = hires ? 4u : 8u;
    uint16_t units = ddf_units(hires, ddfstrt, ddfstop);

    if (units == 0u) {
        return ddf_start(hires, ddfstrt);
    }
    return (uint16_t)(ddf_start(hires, ddfstrt) + (units * unit));
}

/*
 * The plane-per-cell patterns, read from Figures 6-11/6-12's own cells
 * (F-BP12, node012B) and transcribed here as the test's oracle.
 * Cell 0 and cell 4 carry no plane in lores; every hires cell does.
 */
static const uint8_t k_lores_cells[8] = { 0u, 4u, 6u, 2u, 0u, 3u, 5u, 1u };
static const uint8_t k_hires_cells[4] = { 4u, 2u, 3u, 1u };

static uint8_t expected_plane(int hires, uint16_t hpos, uint16_t start, uint8_t bpu)
{
    uint16_t cell;
    uint8_t plane;

    /* [R0556 / ADR-0026 Amendment A2, RATIFIED 2026-11-08: CC-14 re-decided -
     * lores BPU=111 claims BPU=4's cells, hires BPU=111 nothing. Was: "if
     * (bpu == 0u || bpu == 7u) return 0u; - CC-14: BPU=111 claims nothing at
     * all".] */
    if (bpu == 7u && !hires) {
        bpu = 4u;
    }
    if (bpu == 0u || bpu == 7u) {
        return 0u;   /* BPU=000, and hires BPU=111 (CC-14 as rewritten) */
    }
    if (hires) {
        cell = (uint16_t)((hpos - start) & 3u);
        plane = k_hires_cells[cell];
    } else {
        cell = (uint16_t)((hpos - start) & 7u);
        plane = k_lores_cells[cell];
    }
    return (plane != 0u && plane <= bpu) ? plane : 0u;
}

/* ------------------------------------------------------------------ *
 * Setup
 * ------------------------------------------------------------------ */

typedef struct bpl_setup {
    int hires;
    uint8_t bpu;
    uint16_t ddfstrt;
    uint16_t ddfstop;
    int16_t mod1;
    int16_t mod2;
    uint32_t pt;          /* plane 1's pointer; plane n gets pt + n*PT_STRIDE */
    uint16_t diwstrt;
    uint16_t diwstop;
    int enables;
} bpl_setup_t;

#define PT_STRIDE 0x1000u

/*
 * Every register through reg_write, so the beam does not move: the
 * caller decides where the line starts. DMACON goes LAST, so the
 * geometry is never half-programmed with DMA already running.
 */
static void configure(am_machine_t *m, const bpl_setup_t *s)
{
    uint8_t p;

    reg_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, s->diwstrt);
    reg_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, s->diwstop);
    reg_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, s->ddfstrt);
    reg_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, s->ddfstop);
    reg_write(m, AM_CHIPSET_CUSTOM_BPL1MOD, (uint16_t)s->mod1);
    reg_write(m, AM_CHIPSET_CUSTOM_BPL2MOD, (uint16_t)s->mod2);
    for (p = 0u; p < 6u; p++) {
        uint32_t pt = (s->pt + ((uint32_t)p * PT_STRIDE)) & PT_MASK;

        reg_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + (p * 2u)),
                  (uint16_t)((pt >> 16) & 0x0007u));
        reg_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + (p * 2u)),
                  (uint16_t)(pt & 0xFFFEu));
    }
    reg_write(m, AM_CHIPSET_CUSTOM_BPLCON0,
              (uint16_t)((s->hires ? BPLCON0_HIRES : 0u) | BPU(s->bpu)));
    if (s->enables) {
        reg_write(m, AM_CHIPSET_CUSTOM_DMACON,
                  (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
    }
}

/*
 * The standard setup every group starts from: the vertical window wide
 * open (VSTART 0, VSTOP 300 through F-BP7's complement rule - $2C's
 * bit 7 is 0, so V8 is forced to 1 and the stop is 256 + 44), the
 * normal lores fetch window ($38/$D0 - F-BP2's own printed values),
 * zero modulos, DMA on.
 */
static void default_setup(bpl_setup_t *s)
{
    memset(s, 0, sizeof(*s));
    s->hires = 0;
    s->bpu = 4u;
    s->ddfstrt = 0x0038u;
    s->ddfstop = 0x00D0u;
    s->mod1 = 0;
    s->mod2 = 0;
    s->pt = 0x00001000u;
    s->diwstrt = 0x0081u;    /* VSTART 0 */
    s->diwstop = 0x2CC1u;    /* VSTOP 300, the PAL pair's own V half */
    s->enables = 1;
}

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/* ------------------------------------------------------------------ *
 * State equality and wiring (ADR-0015 D8), copied field for field the
 * way every whole-machine suite in this project copies them. The
 * chipset memcmp covers ALL ELEVEN of R0410's new fields for nothing,
 * which is exactly why ADR-0026 D4 refused a stored storage pointer.
 * ------------------------------------------------------------------ */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (a->initialized != b->initialized) {
        return 0;
    }
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) {
        return 0;
    }
    if (a->memory.initialized != b->memory.initialized) {
        return 0;
    }
    if (a->memory.overlay != b->memory.overlay) {
        return 0;
    }
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0;
    }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) {
        return 0;
    }
    if (!(am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)) {
        return 0;
    }
    if (a->bus.initialized != b->bus.initialized) {
        return 0;
    }
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) {
        return 0;
    }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) {
        return 0;
    }
    if (a->bus.prev_ipl != b->bus.prev_ipl) {
        return 0;
    }
    if (a->bus.external_ipl != b->bus.external_ipl) {
        return 0;
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
        && m->memory.chipset == &m->chipset
        && m->memory.timing == &m->timing
        && m->bus.timing == &m->timing
        && m->bus.chipset == &m->chipset
        && m->bus.initialized == 1
        /* [R0563 / ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"), D-A3.3, G2 C-2:
         * the chipset's wiring pointer to Master Machine Time, read by the register-write note, asserted as pointer
         * IDENTITY (ADR-0025 Consequences' form): the hazard is a divergent clock, not an absent one. Thirteen files define
         * this helper at R0563 (grep; R0409's "all eight of them" was its own count), each amended where it lives.] */
        && m->chipset.ipl_clock_src == &m->timing;
}

/* ================================================================== *
 * GROUP 1 - the slot map in lores, BPU 1..4: the CPU never notices
 * ================================================================== */
static void test_group1_lores_slot_map(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint8_t claims[HMAX];
    uint16_t len = 0u;
    uint8_t bpu;

    printf("test_group1_lores_slot_map\n");
    CHECK(compose(&m) == AM_OK, "a machine composes");

    for (bpu = 1u; bpu <= 4u; bpu++) {
        default_setup(&s);
        s.bpu = bpu;
        configure(&m, &s);
        if (!scan_line(&m, claims, &len)) {
            CHECK(0, "the line scan completed");
            return;
        }
        {
            uint16_t start = ddf_start(0, s.ddfstrt);
            uint16_t end = ddf_end(0, s.ddfstrt, s.ddfstop);
            uint16_t h;
            int map_matches = 1;

            for (h = 0u; h < len; h++) {
                int expect = (h >= start && h < end
                              && expected_plane(0, h, start, bpu) != 0u) ? 1 : 0;

                if ((int)claims[h] != expect) {
                    map_matches = 0;
                }
            }
            CHECK(map_matches,
                  "lores BPU 1..4: every claimed colour clock of the line is exactly "
                  "the one Figure 6-11's cells predict, and no other");
            CHECK(count_claims(claims, len, 0) == 0u,
                  "*** and NOT ONE of them is an EVEN slot - the <=4-plane case rides "
                  "slots the 68000 never had (F-AG3/F-BP3), so the CPU cannot tell "
                  "bitplane DMA is running");
            CHECK(count_claims(claims, len, 1) == (uint16_t)(20u * bpu),
                  "the odd-slot claim count is 20 units x BPU");
        }
    }

    /* F-BP3's own figure, reproduced: 80 cycles per line for bitplane
     * DMA at four lores planes. */
    default_setup(&s);
    s.bpu = 4u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        CHECK(count_claims(claims, len, -1) == 80u,
              "*** four lores planes over $38/$D0 claim exactly 80 colour clocks per "
              "line - node012B's own '80 cycles for bitplane DMA', reproduced by the "
              "unit rule rather than assumed by it");
    }

    /* Plane ORDER within one unit, proven by which pointer moves. */
    default_setup(&s);
    s.bpu = 4u;
    configure(&m, &s);
    if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) - 1u))) {
        static const uint8_t k_expect[8] = { 0u, 4u, 6u, 2u, 0u, 3u, 5u, 1u };
        uint16_t cell;
        int order_ok = 1;

        for (cell = 0u; cell < 8u; cell++) {
            uint32_t before[6];
            uint32_t after[6];
            uint8_t p;
            uint8_t moved = 0u;
            uint8_t moved_count = 0u;

            memcpy(before, m.chipset.bpl_pt, sizeof(before));
            if (am_bus_elapse(&m.bus, 1u, &m.memory) != AM_OK) {
                order_ok = 0;
                break;
            }
            memcpy(after, m.chipset.bpl_pt, sizeof(after));
            for (p = 0u; p < 6u; p++) {
                if (after[p] != before[p]) {
                    moved = (uint8_t)(p + 1u);
                    moved_count++;
                }
            }
            /* planes above BPU=4 never claim, so cells 2 and 6 move nothing */
            if (k_expect[cell] != 0u && k_expect[cell] <= 4u) {
                if (moved != k_expect[cell] || moved_count != 1u) {
                    order_ok = 0;
                }
            } else if (moved_count != 0u) {
                order_ok = 0;
            }
        }
        CHECK(order_ok,
              "*** the plane ORDER inside one 8-CCK unit is the figure's own "
              "[-,4,6,2,-,3,5,1]: cell by cell, exactly the predicted pointer moves "
              "by exactly 2, and no other pointer moves at all");
    } else {
        CHECK(0, "the machine reached the colour clock before the window");
    }

    /* A CPU access on a FREE even slot inside the window is undelayed. */
    default_setup(&s);
    s.bpu = 4u;
    configure(&m, &s);
    {
        uint16_t start = ddf_start(0, s.ddfstrt);
        uint16_t free_even = (uint16_t)(start + 8u); /* cell 0 - no plane */

        if (drive_to_hpos(&m, free_even)) {
            uint64_t before = m.timing.cck;
            uint16_t v = 0u;
            am_status_t st = am_memory_read16(&m.memory, CHIP_PROBE, &v);
            uint64_t spent = m.timing.cck - before;

            CHECK(st == AM_OK && spent == 0u,
                  "*** a CPU chip-RAM access standing on a FREE even slot inside an "
                  "active four-plane lores window is granted with ZERO denials - the "
                  "arbiter change costs the un-stolen case nothing");
        } else {
            CHECK(0, "the machine reached a free even slot inside the window");
        }
    }
}

/* ================================================================== *
 * GROUP 2 - the theft at BPU 5 and 6, and the trace that discriminates
 * ================================================================== */
static void test_group2_the_theft(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint8_t claims[HMAX];
    uint16_t len = 0u;
    am_bus_trace_t tr;
    static am_bus_trace_record_t rec[64];

    printf("test_group2_the_theft\n");
    CHECK(compose(&m) == AM_OK, "a machine composes");

    /* BPU=5: plane 5 sits on cell 6, and plane 6 (cell 2) is above the
     * plane count, so exactly ONE even cell in eight is stolen. */
    default_setup(&s);
    s.bpu = 5u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t start = ddf_start(0, s.ddfstrt);
        uint16_t h;
        int only_cell6 = 1;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u && (h & 1u) == 0u) {
                if (((h - start) & 7u) != 6u) {
                    only_cell6 = 0;
                }
            }
        }
        CHECK(only_cell6 && count_claims(claims, len, 0) == 20u,
              "*** BPU=5 lores steals exactly the twenty CELL-6 slots - plane 5's own "
              "cell - and no other even slot; plane 6's cell 2 stays free because 6 > "
              "BPU");
    }

    /* BPU=6: cells 2 and 6 both carry a plane, so forty even slots go. */
    default_setup(&s);
    s.bpu = 6u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t start = ddf_start(0, s.ddfstrt);
        uint16_t h;
        int cells_2_and_6 = 1;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u && (h & 1u) == 0u) {
                uint16_t cell = (uint16_t)((h - start) & 7u);

                if (cell != 2u && cell != 6u) {
                    cells_2_and_6 = 0;
                }
            }
        }
        CHECK(cells_2_and_6 && count_claims(claims, len, 0) == 40u,
              "*** BPU=6 lores steals exactly the CELL-2 and CELL-6 slots, forty of "
              "them - 'if there are more than four bitplanes, bitplane DMA will begin "
              "to steal cycles from the 68000' (F-BP3), located by the figure's cells");
        CHECK(count_claims(claims, len, -1) == 120u,
              "six lores planes over $38/$D0 claim 120 slots per line - 6 x 20, the "
              "figure's own arithmetic (node012B's '160' is the recorded outlier)");
    }

    /* The wait, and the discrimination the trace exists for. */
    default_setup(&s);
    s.bpu = 6u;
    configure(&m, &s);
    {
        uint16_t start = ddf_start(0, s.ddfstrt);
        uint16_t stolen = (uint16_t)(start + 8u + 2u);   /* cell 2 of the second unit */

        CHECK(am_bus_trace_attach(&m.bus, &tr, rec, 64u) == AM_OK, "a trace attaches");
        if (drive_to_hpos(&m, stolen)) {
            uint64_t before = m.timing.cck;
            uint16_t v = 0u;
            am_status_t st = am_memory_read16(&m.memory, CHIP_PROBE, &v);
            uint64_t spent = m.timing.cck - before;

            CHECK(st == AM_OK && spent == 2u,
                  "*** a CPU chip-RAM access standing on a STOLEN even slot (cell 2, plane "
                  "6) waits TWO colour clocks - cell 3 is plane 2's, the next open slot is "
                  "cell 4 - R0506: the first open slot of either parity, and with BPU=6 the "
                  "odd cell that follows is a bitplane cell too");
            CHECK(tr.count == 1u && rec[0].steal_wait == 2u && rec[0].waits == 0u,
                  "*** and the trace records both as theft: steal_wait 2, waits 0 - "
                  "R0506 retired H-3's mis-phase wait, so `waits` is structurally 0 "
                  "and every denial is a slot another owner held");
        } else {
            CHECK(0, "the machine reached the stolen slot");
        }
        (void)am_bus_trace_detach(&m.bus);
    }

    /* The control: an odd slot NOBODY holds records no wait at all. Before
     * R0506 this control stood inside the fetch window at start + 9 (cell 1)
     * and expected one parity CCK; under R0506 cell 1 is plane 4's slot in a
     * BPU=4 line - a theft, not a mis-phase - so the open odd slot has to be
     * taken OUTSIDE the window, three CCK before DDFSTRT's first fetch, where
     * no plane, sprite or refresh owner stands. */
    default_setup(&s);
    s.bpu = 4u;                        /* four planes steal nothing */
    configure(&m, &s);
    {
        uint16_t start = ddf_start(0, s.ddfstrt);

        CHECK(am_bus_trace_attach(&m.bus, &tr, rec, 64u) == AM_OK, "a trace attaches");
        if (drive_to_hpos(&m, (uint16_t)(start - 3u))) {   /* an open ODD slot */
            uint16_t v = 0u;

            (void)am_memory_read16(&m.memory, CHIP_PROBE, &v);
            CHECK(tr.count == 1u && rec[0].waits == 0u && rec[0].steal_wait == 0u,
                  "*** the control: an access from an odd slot with NOTHING stolen "
                  "records no wait at all - R0506: the odd slot is open, the grant is "
                  "immediate (H-3's one-CCK mis-phase is gone)");
        } else {
            CHECK(0, "the machine reached an odd slot inside the window");
        }
        (void)am_bus_trace_detach(&m.bus);
    }
}

/* ================================================================== *
 * GROUP 3 - hires: the lockout at BPU=4, nothing at 1-2, HALF at 3
 * ================================================================== */
static void test_group3_hires_lockout(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint8_t claims[HMAX];
    uint16_t len = 0u;

    printf("test_group3_hires_lockout\n");
    CHECK(compose(&m) == AM_OK, "a machine composes");

    /* BPU=4: every cell of the 4-CCK unit carries a plane. */
    default_setup(&s);
    s.hires = 1;
    s.bpu = 4u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x00D4u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t start = ddf_start(1, s.ddfstrt);
        uint16_t end = ddf_end(1, s.ddfstrt, s.ddfstop);
        uint16_t h;
        int every_slot = 1;

        for (h = 0u; h < len; h++) {
            int expect = (h >= start && h < end) ? 1 : 0;

            if ((int)claims[h] != expect) {
                every_slot = 0;
            }
        }
        CHECK(every_slot,
              "*** hires BPU=4: EVERY colour clock of the window is claimed - the "
              "lockout, and it is the window's whole span, not a parity class");
        CHECK(count_claims(claims, len, -1) == 160u,
              "*** and there are exactly 160 of them - 'four hires planes need ALL 160 "
              "display-time slots' (F-BP3/node012B), reproduced by the 4-CCK unit rule "
              "and the $D8-suppressed extra unit, not assumed");
    }

    /* BPU=1 and BPU=2: the claimed cells are odd, so nothing is stolen. */
    {
        uint8_t bpu;

        for (bpu = 1u; bpu <= 2u; bpu++) {
            default_setup(&s);
            s.hires = 1;
            s.bpu = bpu;
            s.ddfstrt = 0x003Cu;
            s.ddfstop = 0x00D4u;
            configure(&m, &s);
            if (scan_line(&m, claims, &len)) {
                CHECK(count_claims(claims, len, 0) == 0u
                          && count_claims(claims, len, 1) == (uint16_t)(40u * bpu),
                      "hires with one or two planes steals NOTHING - its cells (3, and "
                      "3+1) are odd, and the even anchor makes cell parity hpos parity");
            }
        }
    }

    /* BPU=3: cell 2 carries plane 3 and cell 2 is EVEN - half the even
     * slots of the window, the case between the two extremes. */
    default_setup(&s);
    s.hires = 1;
    s.bpu = 3u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x00D4u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t start = ddf_start(1, s.ddfstrt);
        uint16_t h;
        int only_cell2 = 1;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u && (h & 1u) == 0u && ((h - start) & 3u) != 2u) {
                only_cell2 = 0;
            }
        }
        CHECK(only_cell2 && count_claims(claims, len, 0) == 40u,
              "*** hires BPU=3 steals exactly HALF the window's even slots - cell 2 "
              "carries plane 3, cell 0 carries plane 4 which is above the count - the "
              "case between 'steals nothing' and 'the lockout'");
    }
}

/* ================================================================== *
 * GROUP 4 - pointers, modulos, the 18-bit wrap, the mode-aware gate
 * ================================================================== */
static void test_group4_pointers_and_modulos(void)
{
    am_machine_t m;
    bpl_setup_t s;

    printf("test_group4_pointers_and_modulos\n");
    CHECK(compose(&m) == AM_OK, "a machine composes");

    /* Odd and even modulos, applied to their own plane sets. */
    default_setup(&s);
    s.bpu = 6u;
    s.mod1 = 4;
    s.mod2 = -2;
    configure(&m, &s);
    if (drive_to_hpos(&m, 0u)) {
        uint32_t before[6];
        uint32_t after[6];
        int all_ok = 1;
        uint8_t p;

        memcpy(before, m.chipset.bpl_pt, sizeof(before));
        if (!drive_to_hpos(&m, 0u) || am_bus_elapse(&m.bus, 227u, &m.memory) != AM_OK) {
            CHECK(0, "one whole PAL line elapsed");
            return;
        }
        memcpy(after, m.chipset.bpl_pt, sizeof(after));
        for (p = 0u; p < 6u; p++) {
            uint8_t plane = (uint8_t)(p + 1u);
            int32_t modulo = ((plane & 1u) != 0u) ? 4 : -2;
            uint32_t expect = (uint32_t)(before[p] + (20u * 2u) + (uint32_t)modulo)
                              & PT_MASK;

            if (after[p] != expect) {
                all_ok = 0;
            }
        }
        CHECK(all_ok,
              "*** every pointer advanced by 2 per fetch (20 words) and then took ITS "
              "OWN modulo - BPL1MOD for the odd planes, BPL2MOD for the even ones "
              "(F-BP1: 'odd/even planes separately')");
    }

    /* The negative modulo and the 18-bit wrap, together: without the
     * mask this pointer would leave chip RAM entirely. */
    CHECK(compose(&m) == AM_OK, "a fresh machine composes");
    default_setup(&s);
    s.bpu = 1u;
    s.mod1 = (int16_t)-32768;
    s.pt = 0u;
    configure(&m, &s);
    if (drive_to_hpos(&m, 0u)) {
        uint32_t expect_unmasked = (uint32_t)((int32_t)(20 * 2) - 32768);

        if (am_bus_elapse(&m.bus, 227u, &m.memory) != AM_OK) {
            CHECK(0, "one whole PAL line elapsed");
            return;
        }
        CHECK(m.chipset.bpl_pt[0] == (expect_unmasked & PT_MASK)
                  && m.chipset.bpl_pt[0] == 0x00078028u,
              "*** a NEGATIVE modulo underflows and is re-masked to bits 18:1 - "
              "$00078028, inside chip RAM. Unmasked it would be $FFFF8028, which is "
              "ROM: the mask is the precondition of the infallibility rule, not a "
              "tidiness");
        CHECK((m.chipset.bpl_pt[0] & 1u) == 0u,
              "and bit 0 stays 0 - 'the pointers always contain an even number' (F-BP11)");
    }

    /* The mode-aware gate, BOTH WAYS. (a) lores, planes above BPU. */
    CHECK(compose(&m) == AM_OK, "a fresh machine composes");
    default_setup(&s);
    s.bpu = 3u;
    s.mod1 = 8;
    s.mod2 = 8;
    configure(&m, &s);
    if (drive_to_hpos(&m, 0u)) {
        uint32_t before[6];
        uint32_t after[6];

        memcpy(before, m.chipset.bpl_pt, sizeof(before));
        (void)am_bus_elapse(&m.bus, 227u, &m.memory);
        memcpy(after, m.chipset.bpl_pt, sizeof(after));
        CHECK(after[3] == before[3] && after[4] == before[4] && after[5] == before[5],
              "lores BPU=3: the pointers of planes 4, 5 and 6 are UNTOUCHED across a "
              "whole line - not fetched, and not advanced by the modulo either");
        CHECK(after[0] != before[0] && after[1] != before[1] && after[2] != before[2],
              "...while planes 1-3 both fetch and take their modulo");
    }

    /* (b) hires BPU=5 and BPU=6 - CC-16, the case the sources do not
     * cover: the hires pattern has no cell for planes 5 and 6, so a
     * bare plane<=BPU would drift their pointers a modulo per line
     * without ever fetching one word. */
    {
        uint8_t bpu;

        for (bpu = 5u; bpu <= 6u; bpu++) {
            CHECK(compose(&m) == AM_OK, "a fresh machine composes");
            default_setup(&s);
            s.hires = 1;
            s.bpu = bpu;
            s.ddfstrt = 0x003Cu;
            s.ddfstop = 0x00D4u;
            s.mod1 = 100;
            s.mod2 = 100;
            configure(&m, &s);
            if (drive_to_hpos(&m, 0u)) {
                uint32_t before[6];
                uint32_t after[6];

                memcpy(before, m.chipset.bpl_pt, sizeof(before));
                (void)am_bus_elapse(&m.bus, 227u, &m.memory);
                memcpy(after, m.chipset.bpl_pt, sizeof(after));
                CHECK(after[4] == before[4] && after[5] == before[5],
                      "*** CC-16: hires with BPU=5 or 6 leaves planes 5 and 6's "
                      "pointers EXACTLY where they were across a full line - the "
                      "pattern gives them no cell, so the modulo gate does not either");
                CHECK(after[0] == ((before[0] + (40u * 2u) + 100u) & PT_MASK)
                          && after[3] == ((before[3] + (40u * 2u) + 100u) & PT_MASK),
                      "...and planes 1-4 fetch their 40 words and take their modulo");
            }
        }
    }
}

/* ================================================================== *
 * GROUP 5 - the seven-case DDF arithmetic table, reproduced by test
 * ================================================================== */
static void test_group5_the_seven_cases(void)
{
    /*
     * Design Sec 4's table. `figure` is the number the SOURCE prints
     * (F-BP2's relations and worked values, F-BP9's two maxima); the
     * rule and then the machine have to produce it.
     */
    static const struct {
        int hires;
        uint16_t strt;
        uint16_t stop;
        uint16_t figure;
        const char *what;
    } k_cases[7] = {
        { 0, 0x0038u, 0x00D0u, 20u, "lores $38/$D0 = 20 (F-BP2's normal window)" },
        { 1, 0x003Cu, 0x00D4u, 40u, "hires $3C/$D4 = 40 (the +1 unit at $D8, allowed)" },
        { 0, 0x0018u, 0x00D8u, 25u, "lores $18/$D8 = 25 (F-BP9's lores maximum)" },
        /* R0565 ADR-0026 A3: amended where it lives. Was 49 ("the +1 unit at $DC,
         * SUPPRESSED - F-BP9's 'only one word is fetched at this limit'"). */
        { 1, 0x0018u, 0x00D8u, 50u, "hires $18/$D8 = 50 (R0565 ADR-0026 A3: the +1 unit at $DC "
                                    "IS fetched at a clamped stop of $D8 - node0072's formula; "
                                    "node0085's 49 is the dissent R-DDF-D8)" },
        { 0, 0x0030u, 0x00D0u, 21u, "lores $30/$D0 = 21 (F-BP6's scroll window)" },
        { 1, 0x003Cu, 0x00D0u, 40u, "hires $3C/$D0 = 40 (I-8: the AHRM never prints this "
                                    "pair, and R0465 rounds the stop up to the "
                                    "DDFSTRT-anchored 8-CCK block - was 39 by F-BP2's "
                                    "own relation, which node0085 falsifies at $18/$D8)" },
        { 1, 0x0038u, 0x00D4u, 41u, "hires scroll $38/$D4 = 41 (F-BP2 + F-BP13)" }
    };
    am_machine_t m;
    bpl_setup_t s;
    unsigned i;

    printf("test_group5_the_seven_cases\n");

    for (i = 0u; i < 7u; i++) {
        char msg[192];

        /* (a) the rule, against the printed figure */
        CHECK(ddf_units(k_cases[i].hires, k_cases[i].strt, k_cases[i].stop)
                  == k_cases[i].figure,
              k_cases[i].what);

        /* (b) the machine, against the same figure. BPU=1 puts exactly
         * one fetch in every unit (lores cell 7, hires cell 3), so the
         * pointer's advance over one line IS the word count x 2. */
        CHECK(compose(&m) == AM_OK, "a machine composes");
        default_setup(&s);
        s.hires = k_cases[i].hires;
        s.bpu = 1u;
        s.ddfstrt = k_cases[i].strt;
        s.ddfstop = k_cases[i].stop;
        s.pt = 0x00002000u;
        configure(&m, &s);
        if (drive_to_hpos(&m, 0u)) {
            uint32_t before = m.chipset.bpl_pt[0];
            uint32_t after;

            (void)am_bus_elapse(&m.bus, 227u, &m.memory);
            after = m.chipset.bpl_pt[0];
            snprintf(msg, sizeof(msg),
                     "...and the machine fetches %u words on that line (pointer moved "
                     "%u bytes)", (unsigned)k_cases[i].figure,
                     (unsigned)(after - before));
            CHECK(after - before == (uint32_t)(k_cases[i].figure * 2u), msg);
        } else {
            CHECK(0, "the machine reached the line wrap");
        }
    }
}

/* ================================================================== *
 * GROUP 6 - per-slot enable semantics (CC-13's trigger, fired)
 * ================================================================== */
static void test_group6_per_slot_enables(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint16_t which;

    printf("test_group6_per_slot_enables\n");

    for (which = 0u; which < 2u; which++) {
        uint16_t bit = (which == 0u) ? DMACON_BPLEN : DMACON_DMAEN;

        CHECK(compose(&m) == AM_OK, "a machine composes");
        default_setup(&s);
        s.bpu = 4u;
        configure(&m, &s);
        /* Stand mid-window, just past a fetch, and pull the bit. */
        if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) + 16u))) {
            uint32_t frozen[6];

            reg_write(&m, AM_CHIPSET_CUSTOM_DMACON, bit);   /* CLR: bit 15 = 0 */
            memcpy(frozen, m.chipset.bpl_pt, sizeof(frozen));
            (void)am_bus_elapse(&m.bus, 16u, &m.memory);
            CHECK(memcmp(frozen, m.chipset.bpl_pt, sizeof(frozen)) == 0,
                  (which == 0u)
                      ? "*** BPLEN cleared mid-line stops the NEXT fetch and every one "
                        "after it - the enables are evaluated PER SLOT (CC-13's "
                        "question, decided)"
                      : "*** DMAEN cleared mid-line does the same - the master enable "
                        "gates the channel at each slot, not at the line");
            CHECK(am_chipset_bitplane_claims(&m.chipset) == 0,
                  "...and nothing is claimed while the bit is down");
            /* takes back nothing: the pointers stand where they stood */
            reg_write(&m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | bit));
            CHECK(memcmp(frozen, m.chipset.bpl_pt, sizeof(frozen)) == 0,
                  "...and re-enabling takes nothing back and rewinds nothing: the "
                  "pointers are exactly where the disable left them");
        } else {
            CHECK(0, "the machine reached the middle of the window");
        }
    }

    /*
     * THE BOUNDARY IS ENABLE-INDEPENDENT (ADR-0026 D2's first settled
     * edge). The enables gate FETCHING; the modulo boundary is the
     * window's own geometry, so a mid-line disable does not swallow a
     * pending add.
     */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 1u;
    s.mod1 = 64;
    configure(&m, &s);
    if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) + 16u))) {
        uint32_t frozen;

        reg_write(&m, AM_CHIPSET_CUSTOM_DMACON, DMACON_BPLEN);   /* CLR */
        frozen = m.chipset.bpl_pt[0];
        (void)drive_to_hpos(&m, 0u);
        CHECK(m.chipset.bpl_pt[0] == ((frozen + 64u) & PT_MASK),
              "*** a mid-line DISABLE does not suppress the pending modulo: the fetch "
              "stops at once, and the add still happens at the window's own end - the "
              "enables gate fetching, the boundary is geometry");
    } else {
        CHECK(0, "the machine reached the middle of the window");
    }
}

/* ================================================================== *
 * GROUP 7 - the vertical gate, the moved edge, the wrap backstop
 * ================================================================== */
static void test_group7_vertical_and_boundary(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint16_t line;
    int gate_exact = 1;

    printf("test_group7_vertical_and_boundary\n");
    CHECK(compose(&m) == AM_OK, "a machine composes");

    /*
     * VSTART 100, VSTOP 200 - and the VSTOP value is chosen THROUGH
     * F-BP7's complement rule rather than around it, which is what
     * makes this test about the rule.
     *
     * A PROPERTY OF THE RULE, WORTH WRITING DOWN because it caught this
     * test's first draft: since V8 is forced to the COMPLEMENT of V7,
     * a 9-bit VSTOP of 0..127 IS UNREACHABLE. A written V half below
     * $80 has V7 clear, so V8 becomes 1 and the stop lands in 256..383;
     * a V half of $80 or above gives 128..255. The two reachable bands
     * are exactly [128,255] and [256,383], and the first draft here
     * asked for VSTOP 102 - which no DIWSTOP value can produce. That is
     * the hardware's rule, not a limitation of the model, and it is why
     * the historical pairs ($2CC1 -> 300, $F4C1 -> 244) sit where they
     * do.
     *
     * $C800: V half $C8 = 200, bit 7 SET, so V8 is forced to 0 and
     * VSTOP is 200 exactly.
     */
    default_setup(&s);
    s.bpu = 1u;
    s.diwstrt = 0x6400u;   /* VSTART 100 */
    s.diwstop = 0xC800u;   /* V half $C8 -> V7 = 1 -> V8 = 0 -> VSTOP 200 */
    configure(&m, &s);
    {
        static const uint16_t k_lines[6] = { 99u, 100u, 101u, 198u, 199u, 200u };
        unsigned li;

        for (li = 0u; li < 6u; li++) {
            uint32_t before;
            uint32_t after;

            line = k_lines[li];
            if (!drive_to(&m, line, 0u)) {
                gate_exact = 0;
                break;
            }
            before = m.chipset.bpl_pt[0];
            (void)am_bus_elapse(&m.bus, 227u, &m.memory);
            after = m.chipset.bpl_pt[0];
            if ((line >= 100u && line < 200u) != (after != before)) {
                gate_exact = 0;
            }
        }
    }
    CHECK(gate_exact,
          "*** the vertical gate is EXACT at both edges: lines 100, 101, 198 and 199 "
          "fetch, lines 99 and 200 do not - VSTART <= vpos < VSTOP, with VSTOP "
          "composed through F-BP7's complement rule (node002C: 'the vertical bitplane "
          "DMA timing is identical to the display window')");
    {
        /* The two historical pairs, composed through the same rule -
         * the check that the rule is right rather than merely applied. */
        am_machine_t h;
        int pal_ok;
        int ntsc_ok;

        CHECK(compose(&h) == AM_OK, "a machine composes");
        default_setup(&s);
        s.bpu = 1u;
        s.diwstrt = 0x2C81u;
        s.diwstop = 0x2CC1u;         /* PAL:  VSTART 44, VSTOP 300 */
        configure(&h, &s);
        pal_ok = drive_to(&h, 299u, 0u);
        if (pal_ok) {
            uint32_t before = h.chipset.bpl_pt[0];

            (void)am_bus_elapse(&h.bus, 227u, &h.memory);
            pal_ok = (h.chipset.bpl_pt[0] != before);
            before = h.chipset.bpl_pt[0];
            (void)am_bus_elapse(&h.bus, 227u, &h.memory);   /* line 300 */
            pal_ok = pal_ok && (h.chipset.bpl_pt[0] == before);
        }
        CHECK(pal_ok,
              "*** the historical PAL pair $2C81/$2CC1 composes lines 44..299 through "
              "the complement rule - 256 lines, the standard's own count: line 299 "
              "fetches and line 300 does not");

        CHECK(compose(&h) == AM_OK, "a machine composes");
        s.diwstop = 0xF4C1u;         /* NTSC: VSTART 44, VSTOP 244 */
        configure(&h, &s);
        ntsc_ok = drive_to(&h, 243u, 0u);
        if (ntsc_ok) {
            uint32_t before = h.chipset.bpl_pt[0];

            (void)am_bus_elapse(&h.bus, 227u, &h.memory);
            ntsc_ok = (h.chipset.bpl_pt[0] != before);
            before = h.chipset.bpl_pt[0];
            (void)am_bus_elapse(&h.bus, 227u, &h.memory);   /* line 244 */
            ntsc_ok = ntsc_ok && (h.chipset.bpl_pt[0] == before);
        }
        CHECK(ntsc_ok,
              "*** and the historical NTSC pair $2C81/$F4C1 composes lines 44..243 - "
              "200 lines, that standard's own count. One rule, two printed pairs, both "
              "reproduced: the complement rule is checked, not merely applied");
    }

    /* A mid-line DDFSTOP moved BEHIND hpos fires the modulo at the very
     * next colour clock - the boundary's second settled edge. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 1u;
    s.mod1 = 256;
    configure(&m, &s);
    if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) + 24u))) {
        uint32_t before = m.chipset.bpl_pt[0];

        reg_write(&m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x0038u);   /* window ends at $3F */
        CHECK(m.chipset.bpl_pt[0] == before,
              "the register write itself moves no pointer");
        (void)am_bus_elapse(&m.bus, 1u, &m.memory);
        CHECK(m.chipset.bpl_pt[0] == ((before + 256u) & PT_MASK),
              "*** a DDFSTOP write that puts the window's end BEHIND hpos fires the "
              "modulo at the very NEXT colour clock - deterministic, per-CCK honest, "
              "and BPLxPT reflects it");
        (void)am_bus_elapse(&m.bus, 8u, &m.memory);
        CHECK(m.chipset.bpl_pt[0] == ((before + 256u) & PT_MASK),
              "...and exactly once: the add is not repeated every clock outside the "
              "window");
    } else {
        CHECK(0, "the machine reached the middle of the window");
    }

    /*
     * THE LINE-WRAP BACKSTOP. The $D8 clamp ends every window by $DB in
     * hires (4-CCK unit) and $DF in lores (8-CCK unit), both short of
     * the 227-CCK PAL line - so no fetch state can ever survive a wrap.
     * Asserted here against the most pathological window a program can
     * write, in BOTH modes.
     */
    {
        int mode;

        for (mode = 0; mode < 2; mode++) {
            uint8_t claims[HMAX];
            uint16_t len = 0u;

            CHECK(compose(&m) == AM_OK, "a machine composes");
            default_setup(&s);
            s.hires = mode;
            s.bpu = 4u;
            s.ddfstrt = 0x0000u;
            s.ddfstop = 0xFFFFu;
            configure(&m, &s);
            if (scan_line(&m, claims, &len)) {
                uint16_t h;
                uint16_t last = 0u;
                int clean_before_start = 1;

                for (h = 0u; h < len; h++) {
                    if (claims[h] != 0u) {
                        last = h;
                        if (h < 0x18u) {
                            clean_before_start = 0;
                        }
                    }
                }
                /* R0565 ADR-0026 A3: amended where it lives - the clamped stop is $D8,
                 * so the hires window ends at $DF too. Was: hires $DB. */
                CHECK(clean_before_start && last == 0x00DFu,
                      mode ? "*** hires: even $0000/$FFFF cannot push the window past "
                             "$DF (R0565 ADR-0026 A3; was $DB) - the $D8 clamp bounds it, "
                             "and the line's remaining colour clocks are the hardware's own "
                             "pointer-reload window"
                           : "*** lores: even $0000/$FFFF cannot push the window past "
                             "$DF - so the line-wrap modulo add is DEFENSIVE AND "
                             "UNREACHABLE, proved rather than asserted");
                CHECK(m.chipset.bpl_fetched == 0u,
                      "...and no fetch bookkeeping survives the line wrap");
            }
        }
    }
}

/* ================================================================== *
 * GROUP 8 - CC-14, CC-16 over a whole line, the clamp, and the DDF
 *           window's own denial bound
 * ================================================================== */
static void test_group8_conventions_and_bounds(void)
{
    am_machine_t m;
    bpl_setup_t s;
    uint8_t claims[HMAX];
    uint16_t len = 0u;

    printf("test_group8_conventions_and_bounds\n");

    /* CC-14: BPU=111 is "Value not used" (F-BP4).
     * [R0556 / ADR-0026 Amendment A2, RATIFIED 2026-11-08: CC-14 RE-DECIDED,
     * both CHECKs rewritten where they live. Was: "BPU=111 claims not one
     * colour clock in a whole line" and "...and no BPLxDAT latch is written"
     * (bpl_dat[0] and bpl_dat[5] stay 0). Now: lores BPU=111 claims exactly
     * BPU=4's 80 odd slots, BPL1DAT takes plane 1's word while BPL5DAT and
     * BPL6DAT keep the CPU's values, planes 5 and 6 get no increment and no
     * modulo; hires BPU=111 still claims nothing. The release's own cases,
     * mid-line edges included, are in releases/R0556_Spooky_Missing_Pictures/
     * tests/host/test_spooky_pictures.c.] */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 7u;
    s.mod1 = 8;
    s.mod2 = 8;
    {
        uint16_t wd;

        for (wd = 0u; wd < 20u; wd++) {   /* plane 1's twenty words of the line */
            (void)am_memory_storage_write16(&m.memory, s.pt + 2u * wd, (uint16_t)(0x1200u + wd));
        }
    }
    configure(&m, &s);
    reg_write(&m, AM_CHIPSET_CUSTOM_BPL5DAT, 0x7777u);
    reg_write(&m, AM_CHIPSET_CUSTOM_BPL6DAT, 0xCCCCu);
    if (scan_line(&m, claims, &len)) {
        CHECK(count_claims(claims, len, -1) == 80u && count_claims(claims, len, 0) == 0u,
              "*** CC-14 as rewritten (ADR-0026 A2): lores BPU=111 claims exactly BPU=4's "
              "80 colour clocks per line, every one of them odd - Agnus fetches four "
              "planes; clamp-to-6 stays rejected");
        CHECK(m.chipset.bpl_dat[0] == 0x1213u
              && m.chipset.bpl_dat[4] == 0x7777u && m.chipset.bpl_dat[5] == 0xCCCCu
              && m.chipset.bpl_pt[4] == ((s.pt + 4u * PT_STRIDE) & PT_MASK)
              && m.chipset.bpl_pt[5] == ((s.pt + 5u * PT_STRIDE) & PT_MASK)
              && m.chipset.bpl_pt[0] == ((s.pt + 40u + 8u) & PT_MASK),
              "...BPL1DAT took plane 1's words (the twentieth, $1213; the pointer 20 words "
              "plus the modulo on), "
              "while planes 5 and 6 took no slot, no increment and no modulo: BPL5DAT "
              "and BPL6DAT keep the CPU's $7777 and $CCCC");
    }
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 7u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x00D4u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        CHECK(count_claims(claims, len, -1) == 0u && m.chipset.bpl_dat[0] == 0u,
              "*** CC-14 as rewritten: hires BPU=111 still claims not one colour clock "
              "and writes no latch");
    }

    /* CC-16 across a FULL line, with the latches watched too. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 6u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x00D4u;
    configure(&m, &s);
    /* seed distinct words under planes 5 and 6 so a stray fetch shows */
    (void)am_memory_storage_write16(&m.memory,
                                    (0x00001000u + 4u * PT_STRIDE) & PT_MASK, 0xA5A5u);
    (void)am_memory_storage_write16(&m.memory,
                                    (0x00001000u + 5u * PT_STRIDE) & PT_MASK, 0x5A5Au);
    if (drive_to_hpos(&m, 0u)) {
        (void)am_bus_elapse(&m.bus, 227u, &m.memory);
        CHECK(m.chipset.bpl_dat[4] == 0u && m.chipset.bpl_dat[5] == 0u,
              "*** CC-16, watched at the latches too: hires BPU=6 never writes "
              "BPL5DAT or BPL6DAT across a whole line, so the distinctive words "
              "planted under their pointers never appear");
    }

    /*
     * THE HARDWARE MASK, and specifically its ASYMMETRY - F-BP8's
     * "bit H3 only respected in Hires Mode", which is what makes the
     * lores mask $F8 and the hires mask $FC.
     *
     * ADDED DURING GATE 3 BY A MUTATION CHECK, and recorded as such:
     * widening the lores mask to $FC broke nothing in the first draft
     * of this suite, because every lores DDF value it used was already
     * a multiple of 8. The probe below is the one that separates them.
     * With $F8, lores DDFSTRT $3C anchors at $38 and plane 1's cell 7
     * lands on $3F; with $FC it would anchor at $3C and land on $43 -
     * and the span $3C..$D0 is not even a whole number of 8-CCK units,
     * so the no-truncation property would go with it. The hires half of
     * the asymmetry is already covered: group 3's slot map is built
     * from a $3C anchor and would not match a $38 one.
     */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 1u;
    s.ddfstrt = 0x003Cu;      /* H3 set - lores must IGNORE it */
    s.ddfstop = 0x00D0u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t h;
        uint16_t first = 0xFFFFu;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u) {
                first = h;
                break;
            }
        }
        CHECK(first == 0x003Fu && count_claims(claims, len, -1) == 20u,
              "*** the LORES mask is $F8, not $FC: DDFSTRT $3C anchors the window at "
              "$38 and plane 1's first claim lands on $3F, 20 words on the line - "
              "'bit H3 only respected in Hires Mode' (F-BP8), which is also what makes "
              "(stop - start) an exact multiple of the 8-CCK unit");
    }

    /* The clamp, both ends, observed as claims. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 4u;
    s.ddfstrt = 0x0000u;      /* below the $18 leftmost limit */
    s.ddfstop = 0x00FFu;      /* above the $D8 rightmost limit */
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t h;
        int nothing_before = 1;
        int nothing_after = 1;

        for (h = 0u; h < 0x18u; h++) {
            if (claims[h] != 0u) {
                nothing_before = 0;
            }
        }
        for (h = 0x00E0u; h < len; h++) {
            if (claims[h] != 0u) {
                nothing_after = 0;
            }
        }
        CHECK(nothing_before,
              "*** the HARDWARE CLAMP's left half: DDFSTRT $00 claims nothing before "
              "$18 - 'the hardware sets ... a leftmost limit to DDFSTRT of ($18)' "
              "(F-BP9), modelled rather than declared a silence");
        CHECK(nothing_after,
              "*** and its right half: DDFSTOP $FF claims nothing at or past $E0 - the "
              "rightmost limit is $D8, and the last lores unit ends at $DF");
    }

    /*
     * THE FETCH ENGINE'S OWN DENIAL BOUND - the property the clamp
     * makes true. Even under the worst window a program can write,
     * twelve even slots at the head of every line are free of BITPLANE
     * claims.
     *
     * AMENDED BY R0411 (ADR-0027's Consequences), which is why this
     * block no longer says "the bounded denial loop". What is asserted
     * below is exactly what these two assertions ever tested - a
     * machine whose only DMA claimant is the fetch engine, since this
     * suite's configure() writes DMAEN|BPLEN and never COPEN - and it
     * is still true. What is NO LONGER TRUE, and used to be claimed
     * here and in am_bus.c, is the generalization: the Copper claims
     * every even slot of a back-to-back MOVE run with no gap at all, so
     * no register value bounds the bus's denial loop any more. That is
     * historically faithful (F-CP8's "steals memory cycles from ... the
     * 680x0") and test_copper.c's group 9 asserts the truth of it -
     * total starvation for the run's duration, progress at the WAIT.
     * The numbers below are untouched; only the claim they are
     * described as supporting is.
     */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 4u;
    s.ddfstrt = 0x0000u;
    s.ddfstop = 0xFFFFu;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t h;
        uint16_t free_even = 0u;

        for (h = 0u; h < 0x18u; h += 2u) {
            if (claims[h] == 0u) {
                free_even++;
            }
        }
        CHECK(free_even == 12u,
              "*** twelve even slots per line ($00-$16) are ALWAYS free of BITPLANE "
              "claims, whatever DDFSTRT/DDFSTOP say - F-BP9's clamp, so no DDF value "
              "can let the fetch engine hold the 68000 off for a whole line (R0411 "
              "retired the wider claim: a Copper MOVE run takes every even slot)");
    }
    /* ...and the loop actually terminates, from the worst starting point. */
    if (drive_to_hpos(&m, 0x0018u)) {
        uint64_t before = m.timing.cck;
        uint16_t v = 0u;
        am_status_t st = am_memory_read16(&m.memory, CHIP_PROBE, &v);
        uint64_t spent = m.timing.cck - before;

        CHECK(st == AM_OK && spent > 0u && spent < 227u,
              "*** a CPU access issued at the first colour clock of a full hires "
              "lockout IS granted, inside the same line - the fetch engine's denial is "
              "bounded by the clamp, not merely 'usually short' (a statement about "
              "THIS claimant; the machine's own bound is retired at R0411)");
    } else {
        CHECK(0, "the machine reached $18 under the lockout window");
    }

    /* The $D8 hires suppression, as a span rather than a count. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 4u;
    s.ddfstrt = 0x0018u;
    s.ddfstop = 0x00D8u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t h;
        uint16_t last = 0u;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u) {
                last = h;
            }
        }
        /* R0565 ADR-0026 A3: amended where it lives. Was: last $DB and 49 x 4. */
        CHECK(last == 0x00DFu && count_claims(claims, len, -1) == (uint16_t)(50u * 4u),
              "*** hires $18/$D8: the further unit at $DC IS fetched (R0565 ADR-0026 A3, "
              "node0072's formula; was SUPPRESSED, F-BP9), so the window ends at $DF and "
              "50 words per plane are fetched");
    }

    /* CC-15: a window inverted AFTER the clamp claims nothing. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 4u;
    s.ddfstrt = 0x00D0u;
    s.ddfstop = 0x0038u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        CHECK(count_claims(claims, len, -1) == 0u,
              "*** CC-15, re-scoped to the genuine residue: a window whose stop is "
              "before its start AFTER clamping claims nothing at all");
    }

    /*
     * CC-15 IN HIRES - THE ONE HAZARD R0465's ROUND-UP CREATES, and the
     * case the lores one above cannot guard.
     *
     * ADDED AT R0465's GATE 3 (ADR-0026 Amendment A1, condition C-1,
     * raised by two of the four blind Gate 2 attempts). Read without its
     * scoping clause, "the stop is rounded up to the DDFSTRT-anchored
     * 8-CCK block" would round an INVERTED window's stop forward past
     * its start and hand it a window to claim - $38 rounded against a
     * $3C anchor is exactly that shape. The rule therefore returns on
     * the inversion FIRST and rounds afterwards, and this case is what
     * holds the order in place: the lores case above rides
     * default_setup, which sets hires = 0 (:385), where the rounding is
     * a provable no-op and so guards nothing at all.
     *
     * $3C/$38 is A1's own worked example: Kickstart's DDFSTRT against a
     * stop below it.
     */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 4u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x0038u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        CHECK(count_claims(claims, len, -1) == 0u,
              "*** CC-15 IN HIRES: an inverted window claims nothing even under "
              "R0465's round-up - the rounding runs AFTER the inverted-window return, "
              "never before it, so a stop below its own start is never rounded into "
              "validity");
    }
    CHECK(ddf_units(1, 0x003Cu, 0x0038u) == 0u,
          "...and the test's own oracle transcribes that ORDER, not just that rule: "
          "it returns 0 for the same window, so the two cannot drift apart");

    /*
     * THE $D8 GUARD, AND THE D2 BOUND IT KEEPS TRUE (A1.7, load-bearing).
     *
     * Where the rounded stop WOULD pass $D8 the stop stands unrounded -
     * which is the whole reason ADR-0026 Decision 2's "the clamp ends
     * every window by $DB in hires" is still true after R0465. Hires
     * $3C/$D8 is the window that exercises it: span $9C = 156 = 4 mod 8,
     * so the round-up wants $3C + 160 = $DC, which is past the clamp and
     * is therefore suppressed. last stays $D8, end stays $DC, the window
     * ends at $DB, and the count stays 40.
     *
     * This is also A1's disclosed DISSENT CLASS B - 24 hires windows
     * where a literal emulator reading fetches two words more - recorded
     * as the declared price of keeping the bound, not smoothed away.
     */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.hires = 1;
    s.bpu = 4u;
    s.ddfstrt = 0x003Cu;
    s.ddfstop = 0x00D8u;
    configure(&m, &s);
    if (scan_line(&m, claims, &len)) {
        uint16_t h;
        uint16_t last = 0u;

        for (h = 0u; h < len; h++) {
            if (claims[h] != 0u) {
                last = h;
            }
        }
        /* R0565 ADR-0026 A3: amended where it lives. The guard itself still holds -
         * the round-up to $DC is suppressed, the stop stays $D8 unrounded - and A3's
         * further unit at a clamped stop of $D8 is then fetched: 41 words, last $DF.
         * Was: last $DB and 40 x 4. */
        CHECK(last == 0x00DFu && count_claims(claims, len, -1) == (uint16_t)(41u * 4u),
              "*** the $D8 GUARD: on hires $3C/$D8 the round-up would reach $DC, so it "
              "is SUPPRESSED - the stop stays $D8 - and A3's further unit at the clamped "
              "stop $D8 is fetched: the window ends at $DF and 41 words per plane are "
              "fetched (R0565 ADR-0026 A3; was $DB and 40)");
    }
    CHECK(ddf_units(1, 0x003Cu, 0x00D8u) == 41u
              && ddf_end(1, 0x003Cu, 0x00D8u) == 0x00E0u,
          "...and the oracle agrees: 41 units and an end of $E0 (R0565 ADR-0026 A3; was "
          "40 and $DC, 'never $E0' - D2's bound now reads $DF in either mode)");
}

/* ================================================================== *
 * GROUP 9 - BPLxDAT, the CPU write path, the long-word pointer idiom
 * ================================================================== */
static void test_group9_latches_and_decode(void)
{
    am_machine_t m;
    bpl_setup_t s;

    printf("test_group9_latches_and_decode\n");

    /* A fetch lands the word it read in that plane's latch. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 4u;
    s.pt = 0x00001000u;
    configure(&m, &s);
    {
        uint8_t p;

        for (p = 0u; p < 4u; p++) {
            uint32_t base = (0x00001000u + ((uint32_t)p * PT_STRIDE)) & PT_MASK;
            uint16_t w;

            for (w = 0u; w < 24u; w++) {
                (void)am_memory_storage_write16(&m.memory, base + (uint32_t)(w * 2u),
                                                (uint16_t)(0x1000u * (p + 1u) + w));
            }
        }
    }
    if (drive_to_hpos(&m, 0u)) {
        (void)am_bus_elapse(&m.bus, 227u, &m.memory);
        CHECK(m.chipset.bpl_dat[0] == 0x1013u && m.chipset.bpl_dat[1] == 0x2013u
                  && m.chipset.bpl_dat[2] == 0x3013u && m.chipset.bpl_dat[3] == 0x4013u,
              "*** each plane's BPLxDAT holds the LAST word its own pointer fetched on "
              "the line - the twentieth, index 19 - and the four planes read four "
              "different regions of chip RAM");
    }

    /* OVERLAY-BLINDNESS (design Sec 3): the sextet never consults OVL,
     * which is correct BY DESIGN for a DMA participant - OVL is a
     * processor-address-space decode property, and Agnus fetches
     * physical chip RAM. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    default_setup(&s);
    s.bpu = 1u;
    s.pt = 0x00000100u;
    configure(&m, &s);
    (void)am_memory_storage_write16(&m.memory, 0x00000100u, 0xBEEFu);
    CHECK(am_memory_set_overlay(&m.memory, 1) == AM_OK, "the reset overlay is asserted");
    /*
     * Stop on the FIRST fetch, not at the end of the line. BPLxDAT is a
     * latch: after a whole line it holds the TWENTIETH word plane 1
     * read, and only $000100 was seeded. Cell 7 of the first lores unit
     * is hpos $3F, and standing on it means its tick has already run.
     */
    if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) + 7u))) {
        uint16_t agnus_saw = m.chipset.bpl_dat[0];
        uint16_t cpu_sees = bus_read16(&m, 0x00000100u);

        CHECK(agnus_saw == 0xBEEFu && cpu_sees == 0x0000u,
              "*** the fetch is OVERLAY-BLIND: with OVL asserted the CPU reads the ROM "
              "image at $000100 while Agnus reads the CHIP RAM underneath it - a DMA "
              "participant does not see a processor-address-space decode property");
    } else {
        CHECK(0, "the machine reached plane 1's first fetch slot");
    }

    /* The decode: twenty-five write-only selects, through $DFF000. */
    CHECK(compose(&m) == AM_OK, "a machine composes");
    CHECK(bus_write16(&m, REG_BPLCON0, 0xB000u) == AM_OK
              && m.chipset.bplcon0 == 0xB000u,
          "BPLCON0 $DFF100 is a plain store - the whole word, including the bits "
          "Denise consumes and this release does not");
    CHECK(bus_write16(&m, REG_DDFSTRT, 0x0038u) == AM_OK
              && bus_write16(&m, REG_DDFSTOP, 0x00D0u) == AM_OK
              && m.chipset.ddfstrt == 0x0038u && m.chipset.ddfstop == 0x00D0u,
          "DDFSTRT $DFF092 and DDFSTOP $DFF094 store what is written - the mask and "
          "the clamp are applied where they are CONSUMED, not on the way in");
    CHECK(bus_write16(&m, REG_DIWSTRT, 0x2C81u) == AM_OK
              && bus_write16(&m, REG_DIWSTOP, 0x2CC1u) == AM_OK
              && m.chipset.diwstrt == 0x2C81u && m.chipset.diwstop == 0x2CC1u,
          "DIWSTRT/DIWSTOP store whole - the horizontal half is Denise's dowry, kept "
          "where it was sourced");
    CHECK(bus_write16(&m, REG_BPL1MOD, 0xFFFEu) == AM_OK
              && bus_write16(&m, REG_BPL2MOD, 0x0028u) == AM_OK
              && m.chipset.bpl1mod == (int16_t)-2 && m.chipset.bpl2mod == (int16_t)40,
          "*** BPL1MOD/BPL2MOD SIGN-LOAD: $FFFE is -2, not 65534 - 'the modulo is two "
          "counts less than the difference' (F-BP10) needs a signed quantity");
    {
        uint8_t p;
        int all_dat = 1;

        for (p = 0u; p < 6u; p++) {
            if (bus_write16(&m, REG_BPLDAT(p), (uint16_t)(0xC000u + p)) != AM_OK
                    || m.chipset.bpl_dat[p] != (uint16_t)(0xC000u + p)) {
                all_dat = 0;
            }
        }
        CHECK(all_dat,
              "all six BPLxDAT latches are CPU-writable - 'may also be written by "
              "either microprocessor' (F-BP1), sourced rather than assumed");
    }

    /* THE POINTER COMPOSITION, and the long-word idiom on top of it. */
    CHECK(bus_write16(&m, REG_BPLPTH(0), 0xFFFFu) == AM_OK
              && m.chipset.bpl_pt[0] == 0x00070000u,
          "*** BPLxPTH takes bits 18:16 and nothing else: $FFFF composes $00070000, "
          "not $FFFF0000 - the 18-bit counter of node0024");
    CHECK(bus_write16(&m, REG_BPLPTL(0), 0xFFFFu) == AM_OK
              && m.chipset.bpl_pt[0] == 0x0007FFFEu,
          "...and BPLxPTL takes bits 15:1 with bit 0 FORCED to 0 - $FFFF composes "
          "$FFFE, so the pointer is always even (F-BP11)");
    CHECK(am_memory_write32(&m.memory, REG_BPLPTH(2), 0x00050029u) == AM_OK
              && m.chipset.bpl_pt[2] == 0x00050028u,
          "*** the AHRM's long-word pointer idiom (node0077: the pointer 'written as "
          "a long word') decomposes into PTH-then-PTL through the EXISTING two-word "
          "path - no new mechanism, and bit 0 still forced");
    CHECK(m.chipset.bpl_pt[1] == 0x00001000u + PT_STRIDE * 0u + 0u
              || m.chipset.bpl_pt[1] == 0u,
          "and the long-word write touched only the two halves it addressed");

    /* Direction and the unclaimed neighbours. */
    CHECK(bus_read16(&m, REG_BPLCON0) == 0x0000u
              && bus_read16(&m, REG_DDFSTRT) == 0x0000u
              && bus_read16(&m, REG_BPLDAT(0)) == 0x0000u,
          "every one of the new selects is WRITE-ONLY: a read is a direction mismatch "
          "and falls to the window's own placeholder (H-M2 applied to direction)");
    {
        uint16_t before = m.chipset.bplcon0;

        CHECK(am_memory_write8(&m.memory, REG_BPLCON0, 0x12u) == AM_OK
                  && m.chipset.bplcon0 == before,
              "a BYTE write to a claimed register is ignored - convention CC-7, "
              "written for the family and inherited unchanged");
    }
    CHECK(bus_write16(&m, REG_BPLCON1, 0x1234u) == AM_OK
              && bus_write16(&m, REG_BPLCON2, 0x5678u) == AM_OK
              && den(&m)->bplcon1 == 0x1234u && den(&m)->bplcon2 == 0x5678u,
          "*** BPLCON1 $102 and BPLCON2 $104 ARE claimed since R0427 (ADR-0037 D2) "
          "and store the word WHOLE - R0410 left them on the placeholder because its "
          "chip-column rule waits for the release that CONSUMES a pure-Denise control "
          "register, and R0427 is it. This assertion was the negative one ('store "
          "nothing') until then: a CLAIM CORRECTION, turned positive, because left "
          "alone it would have gone on passing on a false sentence");
}

/* ================================================================== *
 * GROUP 10 - determinism, wiring, and the new API's argument contract
 * ================================================================== */
static void test_group10_determinism_and_api(void)
{
    static am_machine_t a;
    static am_machine_t b;
    bpl_setup_t s;
    uint16_t i;

    printf("test_group10_determinism_and_api\n");
    CHECK(compose(&a) == AM_OK && compose(&b) == AM_OK, "two machines compose");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "both are wired the way am_machine_init wires a machine, and the wiring "
          "pointers are what machine_state_equal below excludes");

    default_setup(&s);
    s.bpu = 6u;
    s.mod1 = 6;
    s.mod2 = -4;
    configure(&a, &s);
    configure(&b, &s);
    for (i = 0u; i < 512u; i++) {
        (void)am_memory_storage_write16(&a.memory, (uint32_t)(0x1000u + i * 2u),
                                        (uint16_t)(i * 7u));
        (void)am_memory_storage_write16(&b.memory, (uint32_t)(0x1000u + i * 2u),
                                        (uint16_t)(i * 7u));
    }
    CHECK(machine_state_equal(&a, &b),
          "identically configured, they are byte-identical before the frame");

    for (i = 0u; i < 312u; i++) {
        (void)am_bus_elapse(&a.bus, 227u, &a.memory);
        (void)am_bus_elapse(&b.bus, 227u, &b.memory);
    }
    CHECK(machine_state_equal(&a, &b),
          "*** and byte-identical after a WHOLE FETCH-ACTIVE PAL FRAME - 312 lines of "
          "six-plane DMA, 70,824 colour clocks, every pointer, latch and claim - which "
          "is the property ADR-0026 D4 refused a stored storage pointer to keep");
    CHECK(a.chipset.bpl_pt[0] != 0x00001000u,
          "...and the frame really did fetch: plane 1's pointer is not where it started");

    /* The threaded argument's contract. */
    {
        am_machine_t m;
        am_timing_t timing;
        am_chipset_t chipset;
        uint32_t frozen;

        CHECK(compose(&m) == AM_OK, "a machine composes");
        default_setup(&s);
        configure(&m, &s);
        CHECK(am_bus_elapse(&m.bus, 4u, NULL) == AM_OK,
              "*** a NULL storage view is ACCEPTED by every threaded entry point - the "
              "bench posture, where a bus exists and there is nothing to fetch from");
        frozen = m.chipset.bpl_pt[0];
        CHECK(am_bus_elapse(&m.bus, 227u, NULL) == AM_OK
                  && m.chipset.bpl_pt[0] == frozen,
              "...and it FETCHES NOTHING: a whole line with a NULL view moves no "
              "pointer, so a bench chipset is inert rather than reading through a "
              "null pointer");
        CHECK(am_bus_settle(&m.bus, NULL) == AM_OK
                  && am_bus_instruction_boundary(&m.bus, 8u, NULL) == AM_OK,
              "settle and the instruction boundary take the view on the same terms");

        CHECK(am_timing_init(&timing, AM_TIMING_STANDARD_PAL) == AM_OK
                  && am_chipset_init(&chipset) == AM_OK, "a bare chipset and clock");
        CHECK(am_chipset_tick(NULL, &timing, NULL) == AM_ERROR_INVALID_ARGUMENT
                  && am_chipset_tick(&chipset, NULL, NULL) == AM_ERROR_INVALID_ARGUMENT,
              "am_chipset_tick still rejects a NULL chipset or a NULL clock - the "
              "storage view is the only one of the three that may be NULL");
        CHECK(am_chipset_tick(&chipset, &timing, NULL) == AM_OK,
              "...and ticks a bench chipset with no storage at all");
    }

    /* Reset zeroes every new field explicitly (it may not memset). */
    {
        am_machine_t m;
        int all_zero = 1;
        uint8_t p;

        CHECK(compose(&m) == AM_OK, "a machine composes");
        default_setup(&s);
        s.mod1 = 12;
        s.mod2 = 34;
        configure(&m, &s);
        (void)am_bus_elapse(&m.bus, 227u, &m.memory);
        CHECK(am_chipset_reset(&m.chipset) == AM_OK, "the chipset resets");
        for (p = 0u; p < 6u; p++) {
            if (m.chipset.bpl_pt[p] != 0u || m.chipset.bpl_dat[p] != 0u) {
                all_zero = 0;
            }
        }
        CHECK(all_zero && m.chipset.bplcon0 == 0u && m.chipset.ddfstrt == 0u
                  && m.chipset.ddfstop == 0u && m.chipset.diwstrt == 0u
                  && m.chipset.diwstop == 0u && m.chipset.bpl1mod == 0
                  && m.chipset.bpl2mod == 0 && m.chipset.bpl_fetched == 0u
                  && m.chipset.bpl_claimed == 0u,
              "*** am_chipset_reset zeroes EVERY one of the eleven new fields "
              "explicitly - it may not memset, because `initialized` has to survive, "
              "and one omission is a non-deterministic machine after a RESET "
              "instruction");
        CHECK(m.chipset.initialized == 1,
              "...and `initialized` is exactly what survived it");
    }

    /* The claim predicate reads a recorded fact, never a prediction. */
    {
        am_machine_t m;

        CHECK(compose(&m) == AM_OK, "a machine composes");
        default_setup(&s);
        s.bpu = 6u;
        configure(&m, &s);
        if (drive_to_hpos(&m, (uint16_t)(ddf_start(0, s.ddfstrt) + 2u))) {
            int claimed = am_chipset_bitplane_claims(&m.chipset);

            CHECK(claimed == 1 && m.chipset.bpl_claimed == 1u,
                  "*** am_chipset_bitplane_claims READS bpl_claimed and recomputes "
                  "nothing - one spelling of the decision, made by the tick that "
                  "arrived at this colour clock (the R0396 one-spelling lesson, "
                  "applied in advance)");
            reg_write(&m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x0018u);
            CHECK(am_chipset_bitplane_claims(&m.chipset) == 1,
                  "...and a register write at the SAME colour clock cannot "
                  "desynchronize them: the arbiter still sees the decision the tick "
                  "actually took");
        } else {
            CHECK(0, "the machine reached a stolen slot");
        }
    }
}

int main(void)
{
    printf("=== R0410 Bitplane DMA - the fetch engine, the theft, the threaded "
           "storage path ===\n\n");

    test_group1_lores_slot_map();
    printf("\n");
    test_group2_the_theft();
    printf("\n");
    test_group3_hires_lockout();
    printf("\n");
    test_group4_pointers_and_modulos();
    printf("\n");
    test_group5_the_seven_cases();
    printf("\n");
    test_group6_per_slot_enables();
    printf("\n");
    test_group7_vertical_and_boundary();
    printf("\n");
    test_group8_conventions_and_bounds();
    printf("\n");
    test_group9_latches_and_decode();
    printf("\n");
    test_group10_determinism_and_api();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
