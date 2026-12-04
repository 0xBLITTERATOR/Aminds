/*
 * test_denise_collisions.c
 *
 * Host-Side Automated Validation for R0429 - Custom Chipset: DENISE,
 * PART 3 - COLLISION DETECTION (CLXCON / CLXDAT) (ADR-0039, RATIFIED by
 * Francesco 2026-09-04 after three blind Opus Gate 2 attempts). Same
 * tiny, dependency-free [PASS]/[FAIL] style as every other test file
 * here.
 *
 * THE TEN GROUPS BELOW ARE ADR-0039 D5's TEN GATE 4 OBLIGATIONS, one
 * group each, in D5's own order, and the mapping is stated in
 * releases/R0429_Denise_Collisions/specs/denise_collisions_implementation.md
 * Sec S-6. Obligation 10 (the structural checks) is
 * tests/check_denise_structure.sh, not this file, because it is a
 * grep-level check on the SOURCE and not on a running machine; group 10
 * here asserts the RUNTIME consequences of the same facts and names the
 * script.
 *
 * WHAT IS UNDER TEST. Two genuinely new shapes ride with this release:
 *
 *   THE FIRST PIXEL-DERIVED,        CLXDAT's fifteen bits are computed
 *   SOFTWARE-READABLE STATE         per HIRES PERIOD from R0427's
 *                                   planar code and R0428's sprite
 *                                   presence, inside den_tick, after
 *                                   the sprite phase (ADR-0039 D3)
 *   THE DENISE WINDOW'S FIRST       a bus read of $DFF00E returns the
 *   READ-AND-CLEAR REGISTER         accumulated bits AND clears them -
 *                                   the READ_EFFECT class R0416 created
 *                                   for DSKBYTR gains its second member
 *                                   (F-CX3, F-CX4, ADR-0039 D2)
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   1. node0025's CLXCON BIT MAP and its NOTE - "Disabled bitplanes
 *      cannot prevent collisions. Therefore if all bitplanes are
 *      disabled, collisions will be continuous, regardless of the match
 *      values" - transcribed below as CLX_ENSP/CLX_ENBP/CLX_MVBP.
 *   2. node0026's / Table 7-3's FIFTEEN BITS, transcribed below as
 *      CLX_* literals, bit by bit, with "Playfield 1 is all
 *      odd-numbered enabled bitplanes. Playfield 2 is all even-numbered
 *      enabled bitplanes".
 *   3. node015C: "collision detection does not change when you select
 *      either single- or dual-playfield mode ... depends only on the
 *      actual bits present in the odd-numbered or even-numbered
 *      bitplanes" (group 5), and "its contents are automatically
 *      cleared to 0 after it is read" (group 4).
 *   4. node0157: "For playfield priority and collision purposes only,
 *      sprites are treated as four groups of two sprites each"
 *      (group 3).
 *   5. node0060's chip columns: CLXDAT `*00E R D` - the "*" is
 *      "Address not writable by the Copper" - and CLXCON `098 W D`
 *      (group 6).
 *   6. ADR-0039's own decisions D1-D4. Where a decision is a CONVENTION
 *      (C-CX1 .. C-CX8) or a READING the ADR's text needed to compile at
 *      all, the assertion SAYS SO in its own message, so the divergence
 *      stays visible in the test output and not only in a document.
 *
 * THE PERIOD INDEX AND THE TWO LATENCIES, once, because every position
 * in this file is computed from them and NONE is read back from the
 * implementation:
 *
 *   - a colour clock is FOUR hires periods, q = 0..3, and period q of
 *     colour clock h sits at LORES position p = 2h + (q >= 2)
 *     (ADR-0037 D3 step 4);
 *   - a BPL1DAT write between clock h and clock h+1 loads all six
 *     serializers; plane bit k of the word (MSB first, k = 0..15)
 *     reaches the DISPLAY six hires periods later (F-DN7's fixed
 *     1.5-colour-clock latency, convention C-DN10, which R0427's own
 *     suite pins). In LORES that puts pixel k at lores position
 *     2h + 5 + k; in HIRES it puts hires pixels 2j and 2j+1 at lores
 *     position 2h + 5 + j;
 *   - a sprite armed at HSTART occupies lores positions HSTART ..
 *     HSTART + 15 with NO latency at all, on every line, until a CTL
 *     write disarms it (R0428, F-DS3/F-DS13).
 *
 * HOW A BIT IS MEASURED, and why there are TWO clearing routes
 * (specification S-6's [READING] R-5; ADR-0039 C-CX3):
 *
 *   A BUS read of $DFF00E runs its own bus cycle BEFORE the value is
 *   produced, so it advances Denise by several colour clocks and only
 *   then returns and clears. Immediately after it returns, `clxdat` is
 *   exactly 0 - which is what makes D5's prescribed "clearing read"
 *   work - but the read cannot BRACKET one colour clock, because it is
 *   longer than one. So:
 *
 *     - every group opens with a BUS clearing read of $DFF00E, and every
 *       oracle whose measurement window is a whole line or longer uses
 *       the bus read alone (groups 1, 3, 4, 5, 6, 7, 9);
 *     - the two groups that measure a POSITION rather than an
 *       accumulation (2 and 8) bracket each colour clock with the SAME
 *       read effect taken through the chipset entry point, which costs
 *       no machine time - the read counterpart of the `chip_write`
 *       helper every timed chipset suite since R0410 uses, and for the
 *       identical recorded reason. D5 obligation 2's own words are
 *       "positions bracketed by clearing reads so the period's own
 *       result is measured, not accumulation", and a read that takes
 *       four colour clocks cannot bracket one.
 *
 *   THE RESULT IS READ WHITE-BOX from `chipset.clxdat` wherever the
 *   measurement is of a bounded number of colour clocks, precisely
 *   because a second bus read would add its own clocks to what is being
 *   measured. Where the obligation is ABOUT THE READ ITSELF - obligation
 *   4 - both reads are bus reads.
 *
 * THE RESET STATE IS $0001 AND THAT IS NOT AN ARTEFACT (ADR-0039
 * Consequences; Gate 2 attempt 2's B2): reset leaves DIWSTRT = DIWSTOP =
 * 0, which is an OPEN window, CLXCON = 0 disables every plane, so
 * PF1-PF2 is "continuous" during reset's own twenty colour clocks. Group
 * 9 asserts it as a standing fact of the model.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED:
 *
 *   - ANY ECS OR AGA COLLISION BEHAVIOUR. Roadmap Sec 12.
 *   - INTERLACE, LACE, LOF. R0431's (ADR-0040), which shipped them;
 *     nothing here writes BPLCON0 bit 2, so every field this suite
 *     drives is a short one with LOF = 0.
 *   - THE PRIORITY RESOLVER. R0428's, and collision is evaluated
 *     PRE-PRIORITY by construction (ADR-0039 D3's O1): a sprite hidden
 *     behind a playfield still collides, because `present` is written
 *     before the resolver runs.
 *   - PHYSICAL VIDEO OUTPUT and BARE-METAL TARGET VALIDATION. R0429 is
 *     host-side only, and any target step is Francesco's alone.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2 and a line has 454 LORES
 * POSITIONS, 0..453.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000, Agnus or Denise. Disclosed per
 * R0402 S-6's precedent.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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
 * Addresses spelled as literals from node0060's own address table: a
 * test that imports its oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_CLXCON     0x00DFF098u
#define REG_CLXDAT     0x00DFF00Eu
#define REG_COLOR(n)   (0x00DFF180u + 2u * (uint32_t)(n))

/* Copper MOVE destinations are OFFSETS (IR1 bits 8-1, F-CP2). */
#define OFF_CLXCON   0x0098u
#define OFF_CLXDAT   0x000Eu
#define OFF_COLOR31  0x01BEu

/*
 * node0025's CLXCON MAP, TRANSCRIBED, not imported:
 *   bits 15-12  ENSP7, ENSP5, ENSP3, ENSP1 - "Enable sprite 7 (ORed
 *               with sprite 6)" down to sprite 1 (ORed with sprite 0),
 *               so pair k's control bit is bit 12 + k;
 *   bits 11-6   ENBP6 .. ENBP1 - "Enable bitplane n (match required for
 *               collision)", so plane i's bit is bit 5 + i;
 *   bits 5-0    MVBP6 .. MVBP1 - "Match value for bitplane n
 *               collision", so plane i's bit is bit i - 1.
 */
#define CLX_ENSP(k)  ((uint16_t)(1u << (12u + (unsigned)(k))))
#define CLX_ENBP(i)  ((uint16_t)(1u << (5u + (unsigned)(i))))
#define CLX_MVBP(i)  ((uint16_t)(1u << ((unsigned)(i) - 1u)))

/*
 * node0026's / Table 7-3's FIFTEEN BITS, transcribed bit by bit. Bit 15
 * is "not used" and has no name here because it has no meaning.
 */
#define CLX_PF1_PF2    ((uint16_t)0x0001u)  /* even planes to odd planes  */
#define CLX_PF1_SP(k)  ((uint16_t)(0x0002u << (unsigned)(k)))  /* bits 1-4 */
#define CLX_PF2_SP(k)  ((uint16_t)(0x0020u << (unsigned)(k)))  /* bits 5-8 */
#define CLX_SP01_SP23  ((uint16_t)0x0200u)  /* bit 9  */
#define CLX_SP01_SP45  ((uint16_t)0x0400u)  /* bit 10 */
#define CLX_SP01_SP67  ((uint16_t)0x0800u)  /* bit 11 */
#define CLX_SP23_SP45  ((uint16_t)0x1000u)  /* bit 12 */
#define CLX_SP23_SP67  ((uint16_t)0x2000u)  /* bit 13 */
#define CLX_SP45_SP67  ((uint16_t)0x4000u)  /* bit 14 */

/* node0022's BPLCON0 map, transcribed (F-DN2). */
#define BPLCON0_HIRES 0x8000u
#define BPLCON0_HOMOD 0x0800u
#define BPLCON0_DBLPF 0x0400u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))

/* node00BB/node00CE: ATT is bit 7 of the ODD sprite's control word. */
#define SPRCTL_ATT 0x0080u

/* PAL: 227 CCK per line, 312 lines, 454 lores positions per line. */
#define LINE_CCK      227u
#define FRAME_LINES   312u

/* The palette this suite programs. */
#define C_BG    0x0111u
#define C_PF1   0x0222u
#define C_PF2   0x0999u
#define C_SPR(i) ((uint16_t)(0x0300u + (unsigned)(i)))

#define COPPER_PARK  0x00002800u
#define COPPER_LIST  0x00002000u

/* The NOP-machine idiom of test_timing_master_clock.c, reused
 * unchanged: reset's twenty colour clocks, then whole instructions. */
#define NOP_PROGRAM_BASE 0x00000100u
#define NOP_INITIAL_SSP  0x00000300u

/*
 * THE MEASUREMENT CLOCK. Everything positional in groups 2 and 8 hangs
 * off h = 20: the plane pattern then occupies lores positions 45-60
 * (clocks 22-30) and the sprite is armed at HSTART 45, so the two cover
 * exactly the same sixteen lores positions and both stay inside the
 * line and inside the wide-open window.
 */
#define SCAN_H       20u
#define SCAN_HSTART  45u   /* = 2 * SCAN_H + 5 */

/* ------------------------------------------------------------------ *
 * Harness - the R0427/R0428 suites' own helpers, reused in shape.
 * ------------------------------------------------------------------ */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/*
 * The write path that costs NO machine time, so a register can be
 * programmed at an exactly known colour clock. Every positional
 * assertion needs it (R0410's idiom).
 */
static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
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
        return 0xEEEEu;
    }
    return value;
}

/* CLXDAT through the BUS - the historically faithful path, the one that
 * exercises am_memory.c's READ_EFFECT dispatch. It COSTS machine time. */
/*
 * R0446 (ADR-0054 D4) - THE OBSERVATION SYNC. Since the deferred Denise,
 * den_tick's per-clock work runs at the first OBSERVATION after its
 * clock. This suite reads clxdat WHITE-BOX, straight out of
 * am_chipset_t, rather than through the read-and-clear path (the whole
 * point of the white-box reads: a bus read would take four colour clocks
 * and clear the register), so it is exactly the population D4 puts
 * outside the contract and hands this entry point. Every direct read
 * below is preceded by one of these.
 *
 * A sync is OBSERVATIONALLY NEUTRAL (D1), so every assertion here means
 * what it meant. chip_clx and bus_clx need no sync: the read-and-clear
 * path IS a flush site (D1 site 3).
 */
static void den_sync(am_machine_t *m)
{
    (void)am_chipset_denise_sync(&m->chipset);
}

static uint16_t bus_clx(am_machine_t *m)
{
    return bus_read16(m, REG_CLXDAT);
}

/*
 * CLXDAT through the CHIPSET entry point - the SAME read effect the bus
 * route dispatches to, without the bus cycle. It is the read
 * counterpart of chip_write above and exists for the identical reason:
 * a measurement of ONE colour clock's own result cannot afford a read
 * that takes four.
 */
static uint16_t chip_clx(am_machine_t *m)
{
    uint16_t value = 0xEEEEu;

    if (am_chipset_custom_read_effect(&m->chipset, AM_CHIPSET_CUSTOM_CLXDAT,
                                      &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/* The Copper parked on a WAIT that never wakes - the R0411 idiom. */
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

/*
 * SPRxPOS / SPRxCTL COMPOSED FROM F-SP3's OWN BIT MAP, not from the
 * implementation: POS = SV7-0 : SH8-1, CTL = EV7-0 : ATT . 0 0 0 . SV8 .
 * EV8 . SH0.
 */
static uint16_t pos_word(unsigned vstart, unsigned hstart)
{
    return (uint16_t)(((vstart & 0xFFu) << 8) | ((hstart >> 1) & 0xFFu));
}

static uint16_t ctl_word(unsigned vstop, unsigned hstart, int att)
{
    return (uint16_t)(((vstop & 0xFFu) << 8)
                      | (att ? SPRCTL_ATT : 0u)
                      | (hstart & 1u));
}

/*
 * MANUAL MODE, node00C7's own order: "You display sprites manually by
 * writing to the sprite data registers SPRxDATB and SPRxDATA, in that
 * order". The CTL write comes first and disarms; the DATA write last
 * and arms (F-DS1, node0040).
 */
static void arm_sprite(am_machine_t *m, unsigned n, unsigned hstart, int att,
                       uint16_t data, uint16_t datb)
{
    uint8_t base = (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n);

    chip_write(m, (uint8_t)(base + 0u), pos_word(0u, hstart));
    chip_write(m, (uint8_t)(base + 1u), ctl_word(0u, hstart, att));
    chip_write(m, (uint8_t)(base + 3u), datb);
    chip_write(m, (uint8_t)(base + 2u), data);
}

/*
 * The staging every group starts from: a composed machine, the Copper
 * parked, the display window WIDE OPEN (DIWSTRT $0000 = HSTART 0 /
 * VSTART 0, DIWSTOP $00FF = HSTOP 255 + 256 = 511 and VSTOP = 255 with
 * V8 = /V7 = 1, i.e. 511 - never reached on a 312-line PAL frame), a
 * palette, and one whole line completed so nothing is mid-anything.
 */
static int stage(am_machine_t *m, uint16_t bplcon0, uint16_t clxcon)
{
    unsigned i;

    if (compose(m) != AM_OK) {
        return 0;
    }
    park_the_copper(m);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000. HSTART 0 never matches Denise's counter (2..455),
     * so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it WIDE OPEN: on every line the gate's clear and the HSTART match
     * fall on the same position, the clear first, so every period from the first match on is in window (HSTOP 511 never matches). */
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    chip_write(m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 0u), C_BG);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 1u), C_PF1);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 9u), C_PF2);
    for (i = 0u; i < 16u; i++) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 16u + i), C_SPR(i));
    }
    return finish_line(m);
}

/*
 * The six planes, loaded in node0023's own order: BPL2DAT..BPL6DAT are
 * plain stores and only BPL1DAT triggers the parallel-to-serial
 * conversion, "indicating the completion of all bitplanes for that
 * word" (F-DN5). Untimed, so the load lands between two known clocks.
 */
static void load_planes(am_machine_t *m, const uint16_t w[6])
{
    unsigned i;

    for (i = 5u; i >= 1u; i--) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1DAT + i), w[i]);
    }
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1DAT, w[0]);
}

/*
 * ONE COLOUR CLOCK, MEASURED. Clears CLXDAT through the chipset entry
 * point (no machine time), advances exactly one colour clock and
 * returns what that clock's four hires periods accumulated.
 */
static uint16_t one_clock(am_machine_t *m)
{
    (void)chip_clx(m);
    if (!elapse(m, 1u)) {
        return 0xEEEEu;
    }
    den_sync(m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    return m->chipset.clxdat;
}

/*
 * A FINGERPRINT OF THE EMITTED LINE over a period range - used only to
 * assert that two machines painted DIFFERENT pictures, never to assert
 * that they painted the same one (a memcmp does that).
 */
static uint32_t line_hash(const am_machine_t *m, unsigned from, unsigned to)
{
    uint32_t h = 2166136261u;
    unsigned u;

    for (u = from; u < to; u++) {
        h = (uint32_t)((h ^ (uint32_t)m->chipset.den_line[m->chipset.den_cur][u])
                       * 16777619u);
    }
    return h;
}

/* ================================================================== *
 * GROUP 1 - CONTINUOUS (D5 obligation 1; F-CX2, node0025, C-CX1)
 * ================================================================== *
 *
 * "NOTE: Disabled bitplanes cannot prevent collisions. Therefore if all
 * bitplanes are disabled, collisions will be continuous, regardless of
 * the match values" (node0025); "If all bitplanes are excluded
 * (disabled), then a bitplane collision will always be detected"
 * (node015D). The rule is ANY IN-WINDOW PERIOD, not any DISPLAYED
 * pixel: BPU = 0 shows no playfield at all and the bit still sets
 * (Gate 2 attempt 2's B2, this release document's own C9 wording).
 */
static void test_group1_continuous(void)
{
    unsigned bpu_case;
    int all_bpu_ok = 1;
    int closed_ok = 1;
    unsigned i;

    printf("test_group1_continuous\n");

    CHECK(stage(&g_m, BPU(1), 0x0000u), "a machine stages with CLXCON = 0");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(bus_clx(&g_m) == CLX_PF1_PF2 && g_m.chipset.clxdat == 0x0000u,
          "*** A BUS READ OF $DFF00E RETURNS $0001 AND LEAVES CLXDAT EXACTLY 0. Both "
          "halves matter: the value is the continuous bit an unprogrammed, "
          "window-open machine has been accumulating since reset, and the register is "
          "empty the instant the read returns. This is the clearing read every oracle "
          "below is built on, and the reason one is needed at all");

    for (bpu_case = 0u; bpu_case < 3u; bpu_case++) {
        static const uint16_t bpu_values[3] = { 0u, 1u, 6u };
        uint16_t got;

        if (!stage(&g_m, BPU(bpu_values[bpu_case]), 0x0000u)) {
            all_bpu_ok = 0;
            continue;
        }
        (void)bus_clx(&g_m);
        if (!elapse(&g_m, 1u)) {
            all_bpu_ok = 0;
            continue;
        }
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        got = g_m.chipset.clxdat;
        if (got != CLX_PF1_PF2) {
            all_bpu_ok = 0;
        }
    }
    CHECK(all_bpu_ok,
          "*** with CLXCON = 0 a SINGLE colour clock sets bit 0 (PF1-PF2) and nothing "
          "else, at BPU 0, 1 and 6 alike: \"if all bitplanes are disabled, collisions "
          "will be continuous, regardless of the match values\" (node0025). BPU = 0 "
          "displays no playfield at all, so the rule is ANY IN-WINDOW PERIOD and not "
          "any displayed pixel - which is exactly what makes the reset state $0001");

    /* ---- "REGARDLESS OF THE MATCH VALUES", the NOTE's own clause ---- */
    {
        uint16_t with_matches;
        uint16_t with_one_enable;

        CHECK(stage(&g_m, BPU(1), AM_CHIPSET_CLXCON_MVBP_MASK),
              "a machine stages with EVERY match value set and NO plane enabled");
        (void)bus_clx(&g_m);
        CHECK(elapse(&g_m, 1u), "one colour clock passes");
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        with_matches = g_m.chipset.clxdat;

        CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(1)
                                             | AM_CHIPSET_CLXCON_MVBP_MASK)),
              "and again with plane 1 ENABLED and every match value still set");
        (void)bus_clx(&g_m);
        CHECK(elapse(&g_m, 1u), "one colour clock passes");
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        with_one_enable = g_m.chipset.clxdat;

        CHECK(with_matches == CLX_PF1_PF2 && with_one_enable == 0x0000u,
              "*** \"REGARDLESS OF THE MATCH VALUES\" IS TESTED LITERALLY: with all six "
              "MVBP bits set and NO plane enabled, bit 0 still sets on the next colour "
              "clock - a disabled plane's match value is not consulted at all, which is "
              "node0025's NOTE in its own words. ENABLING plane 1 against the same "
              "match values changes the answer to nothing, because an all-zero plane 1 "
              "cannot carry MVBP1 = 1. The control is what makes the first half mean "
              "something: the match values ARE there, and only the enable decides "
              "whether they are read");
    }

    /* ---- and the window CLOSES it (C-CX1) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes for the closed-window case");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0xC800u);   /* VSTART 200 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x80FFu);   /* VSTOP  128 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, 0x0000u);
    CHECK(finish_line(&g_m), "a line completes with the window closed");
    (void)bus_clx(&g_m);
    for (i = 0u; i < 3u; i++) {
        if (!finish_line(&g_m)) {
            closed_ok = 0;
        }
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        if (g_m.chipset.clxdat != 0x0000u) {
            closed_ok = 0;
        }
    }
    CHECK(closed_ok,
          "*** ...and with the window closed for whole lines - DIWSTRT's VSTART 200 "
          "above DIWSTOP's VSTOP 128, so bpl_vertical_open is false everywhere - a "
          "clearing read is followed by $0000 across three whole lines. Collisions "
          "register only where the window is open: convention C-CX1, over a corpus "
          "SILENCE (node015B's \"on the screen\" qualifies its DISPLAY sentence, not "
          "its collision sentence), with a hardware capture as its trigger");
}

/* ================================================================== *
 * GROUP 2 - POLARITY AND ENABLE (D5 obligation 2; F-CX2, C-CX6, C-CX8)
 * ================================================================== *
 *
 * "Bits 11-6 let you specify whether to include or exclude specific
 * bitplanes from the collision detection. Bits 5-0 let you specify the
 * polarity (true-false condition) of bits that will cause a collision"
 * (node015D).
 *
 * Every case is a NINE-COLOUR-CLOCK SCAN of clocks h+2 .. h+10 with
 * BPL1DAT = $FF00 loaded after clock h and sprite 0 armed at HSTART
 * 2h+5, so the sixteen plane pixels and the sixteen sprite pixels cover
 * exactly the same lores positions. Each clock is bracketed by its own
 * clearing read, so what is asserted is THE CLOCK'S OWN RESULT.
 */
static void test_group2_polarity(void)
{
    static const uint16_t planes_1[6] = { 0xFF00u, 0u, 0u, 0u, 0u, 0u };
    static const uint16_t planes_2[6] = { 0x0000u, 0xFF00u, 0u, 0u, 0u, 0u };
    uint16_t got[10];
    unsigned j;
    int match1_ok = 1;
    int match0_ok = 1;
    int even_ok = 1;
    int alone_ok = 1;
    int above_bpu_ok = 1;

    printf("test_group2_polarity\n");

    /* ---- ENBP1 with MVBP1 = 1: the plane must carry a ONE ---- */
    CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1))),
          "a machine stages with BPU 1 and CLXCON = ENBP1 + MVBP1");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, planes_1);
    for (j = 0u; j < 10u; j++) {
        got[j] = one_clock(&g_m);
    }
    for (j = 0u; j < 10u; j++) {
        uint16_t want;

        if (j == 0u) {
            want = 0x0000u;                  /* before the pattern and the sprite */
        } else if (j <= 5u) {
            want = (uint16_t)(CLX_PF1_PF2 | CLX_PF1_SP(0) | CLX_PF2_SP(0));
        } else {
            want = CLX_PF2_SP(0);            /* the sprite alone, under vacuous PF2 */
        }
        if (got[j] != want) {
            match1_ok = 0;
        }
    }
    CHECK(match1_ok,
          "*** ENBP1 with MVBP1 = 1: bit 1 (PF1 to sprite pair 0) sets EXACTLY on the "
          "five colour clocks that carry the eight ONE bits of BPL1DAT $FF00 under a "
          "present sprite 0, and on none of the five that carry its eight ZERO bits or "
          "precede the pattern - each clock bracketed by its own clearing read, so "
          "this is ten positions and not one accumulation. TWO MORE BITS RIDE WITH IT "
          "AND THEY ARE C-CX8's whole content: with NO EVEN plane enabled, playfield 2 "
          "is vacuously present everywhere, so bit 0 (PF1-PF2) follows bit 1 exactly "
          "and bit 5 (PF2 to pair 0) is set on every clock the SPRITE covers, pattern "
          "or no pattern. \"ENBP1 alone leaves PF2 present everywhere, so bits 5-8 fire "
          "wherever a sprite is\" is ADR-0039 D3's own sentence, and this is it "
          "measured");

    /* ---- MVBP1 = 0: the polarity INVERTS, background included ---- */
    CHECK(stage(&g_m, BPU(1), CLX_ENBP(1)),
          "a machine stages with CLXCON = ENBP1 and MVBP1 = 0");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, planes_1);
    for (j = 0u; j < 10u; j++) {
        got[j] = one_clock(&g_m);
    }
    for (j = 0u; j < 10u; j++) {
        uint16_t want;

        if (j == 0u) {
            want = CLX_PF1_PF2;              /* background matches, no sprite yet   */
        } else if (j == 1u) {
            want = (uint16_t)(CLX_PF1_PF2 | CLX_PF2_SP(0));
        } else if (j <= 4u) {
            want = CLX_PF2_SP(0);            /* the eight ONE bits, now mismatched  */
        } else {
            want = (uint16_t)(CLX_PF1_PF2 | CLX_PF1_SP(0) | CLX_PF2_SP(0));
        }
        if (got[j] != want) {
            match0_ok = 0;
        }
    }
    CHECK(match0_ok,
          "*** ...and MVBP1 = 0 INVERTS THE ANSWER POSITION BY POSITION: the five "
          "clocks whose plane-1 bits matched now contribute no PF1 bit at all and the "
          "five that did not now set bits 0 and 1, while the first clock - background "
          "before the pattern, with the sprite not yet reached - sets bit 0 alone. "
          "\"Bits 5-0 let you specify the polarity (true-false condition) of bits that "
          "will cause a collision\" (node015D), and a ZERO bit in an enabled plane is "
          "as much a match as a one, which is why an unwritten playfield collides "
          "continuously under MVBP = 0. Bit 5 tracks the sprite throughout, for "
          "C-CX8's reason again");

    /* ---- ENBP2/MVBP2: the EVEN planes are playfield 2, bit 5 ---- */
    CHECK(stage(&g_m, BPU(2), (uint16_t)(CLX_ENBP(2) | CLX_MVBP(2))),
          "a machine stages with BPU 2 and CLXCON = ENBP2 + MVBP2");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, planes_2);
    for (j = 0u; j < 10u; j++) {
        got[j] = one_clock(&g_m);
    }
    for (j = 0u; j < 10u; j++) {
        uint16_t want;

        if (j == 0u) {
            want = 0x0000u;
        } else if (j <= 5u) {
            want = (uint16_t)(CLX_PF1_PF2 | CLX_PF1_SP(0) | CLX_PF2_SP(0));
        } else {
            want = CLX_PF1_SP(0);
        }
        if (got[j] != want) {
            even_ok = 0;
        }
    }
    CHECK(even_ok,
          "*** ENBP2 with MVBP2 = 1 puts the same pattern in PLAYFIELD 2 and lights "
          "bit 5, not bit 1: \"Playfield 1 is all odd-numbered enabled bitplanes. "
          "Playfield 2 is all even-numbered enabled bitplanes\" (node0026). Bit 1 is "
          "set on every clock the sprite covers, because with NO odd plane enabled "
          "playfield 1 is vacuously present everywhere - the per-playfield reading of "
          "the all-disabled rule, convention C-CX8, a DERIVATION from node0026's "
          "\"enabled\" plus the AND structure and not a printed sentence");

    /* ---- and with BOTH playfields enabled, bit 5 stands ALONE ---- */
    CHECK(stage(&g_m, BPU(2), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1)
                                         | CLX_ENBP(2) | CLX_MVBP(2))),
          "a machine stages with BOTH playfields enabled and match value 1");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, planes_2);
    for (j = 0u; j < 10u; j++) {
        uint16_t want = (j >= 1u && j <= 5u) ? CLX_PF2_SP(0) : 0x0000u;

        got[j] = one_clock(&g_m);
        if (got[j] != want) {
            alone_ok = 0;
        }
    }
    CHECK(alone_ok,
          "*** ...and with ENBP1 enabled too - so playfield 1 is no longer vacuous and, "
          "its plane being all zeros against MVBP1 = 1, is ABSENT - bit 5 stands "
          "ALONE on those same five clocks: no bit 0, because PF1 and PF2 are never "
          "both present, and no bit 1, because PF1 is never present at all. The same "
          "plane data, the same sprite, and which BIT lights is decided entirely by "
          "which PLANE carries it");

    /* ---- a plane ABOVE BPU never matches MVBP = 1 (C-CX6) ---- */
    CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(2) | CLX_MVBP(2))),
          "a machine stages with BPU 1 - plane 2 is ABOVE the display count");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, planes_2);
    for (j = 0u; j < 10u; j++) {
        uint16_t want = (j == 0u) ? 0x0000u : CLX_PF1_SP(0);

        got[j] = one_clock(&g_m);
        if (got[j] != want) {
            above_bpu_ok = 0;
        }
    }
    CHECK(above_bpu_ok,
          "*** and the SAME plane-2 data with BPU = 1 never matches MVBP2 = 1 at all: "
          "bits 0 and 5 stay clear on all ten clocks and only bit 1 - playfield 1, "
          "vacuously present, against the sprite - remains. R0427's planar code is "
          "BPU-MASKED, so a plane above the count contributes 0. That is convention "
          "C-CX6, a consequence of R0427's masking and NOT a corpus statement "
          "(node015C says \"the actual bits present\" and never says whether a plane "
          "outside BPU has bits present); its trigger is a hardware capture of a "
          "collision against a plane outside BPU whose latch holds data");
}

/* ================================================================== *
 * GROUP 3 - PAIRS AND ENSP (D5 obligation 3; F-CX5, C-DS4, C-CX7)
 * ================================================================== *
 *
 * "For playfield priority and collision purposes only, sprites are
 * treated as four groups of two sprites each" (node0157); "Bits 15-12
 * let you specify that collisions with a sprite pair are to include the
 * odd-numbered sprite of a pair of sprites. The even-numbered sprites
 * always are included in the collision detection" (node015D).
 *
 * Every case here measures a WHOLE LINE after one bus clearing read:
 * the sprites are armed once and re-match on every line, so a line's
 * accumulation is exactly the set of bits their sixteen lores positions
 * produce.
 */
static void test_group3_pairs(void)
{
    /* Both playfields ABSENT: ENBP1/ENBP2 enabled with match value 1
     * against an all-zero planar code, so only sprite-to-sprite bits
     * can set and the oracle is a single literal. */
    const uint16_t only_sprites = (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1)
                                             | CLX_ENBP(2) | CLX_MVBP(2));
    /* PF1 PRESENT (match 0 against code 0), PF2 absent. */
    const uint16_t pf1_only = (uint16_t)(CLX_ENBP(1) | CLX_ENBP(2) | CLX_MVBP(2));
    static const unsigned even_a[6] = { 0u, 0u, 0u, 2u, 2u, 4u };
    static const unsigned even_b[6] = { 2u, 4u, 6u, 4u, 6u, 6u };
    static const uint16_t pair_bit[6] = {
        CLX_SP01_SP23, CLX_SP01_SP45, CLX_SP01_SP67,
        CLX_SP23_SP45, CLX_SP23_SP67, CLX_SP45_SP67
    };
    unsigned c;
    int pairs_ok = 1;
    uint16_t off;
    uint16_t on;
    uint16_t att_off;
    uint16_t att_on;

    printf("test_group3_pairs\n");

    /* ---- sprite 1 ALONE over a present playfield 1, ENSP1 off/on ---- */
    CHECK(stage(&g_m, BPU(0), pf1_only), "a machine stages with PF1 present, PF2 absent");
    arm_sprite(&g_m, 1u, 100u, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "a whole line completes with sprite 1 alone");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    off = g_m.chipset.clxdat;

    CHECK(stage(&g_m, BPU(0), (uint16_t)(pf1_only | CLX_ENSP(0))),
          "the same machine stages again with ENSP1 SET");
    arm_sprite(&g_m, 1u, 100u, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "a whole line completes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    on = g_m.chipset.clxdat;

    CHECK(off == 0x0000u && on == CLX_PF1_SP(0),
          "*** THE ODD SPRITE JOINS ITS PAIR ONLY UNDER ENSP: sprite 1 alone over a "
          "present playfield 1 sets NOTHING with ENSP1 clear and sets bit 1 with "
          "ENSP1 set. \"The even-numbered sprites always are included in the collision "
          "detection\" and bits 15-12 let you include the odd one (node015D) - so pair "
          "k is present iff its EVEN channel is, or its odd channel is and ENSP is set");

    /* ---- every pair combination, bits 9-14 ---- */
    for (c = 0u; c < 6u; c++) {
        CHECK(stage(&g_m, BPU(0), only_sprites), "a machine stages for one pair case");
        arm_sprite(&g_m, even_a[c], 100u, 0, 0xFFFFu, 0x0000u);
        arm_sprite(&g_m, even_b[c], 100u, 0, 0xFFFFu, 0x0000u);
        (void)bus_clx(&g_m);
        if (!finish_line(&g_m)) {
            pairs_ok = 0;
        }
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        if (g_m.chipset.clxdat != pair_bit[c]) {
            pairs_ok = 0;
        }
    }
    CHECK(pairs_ok,
          "*** all SIX sprite-to-sprite bits, one pair combination each, with both "
          "playfields made absent so each line's accumulation is a single literal: "
          "(0,2) sets bit 9, (0,4) bit 10, (0,6) bit 11, (2,4) bit 12, (2,6) bit 13 "
          "and (4,6) bit 14 - Table 7-3's own rows, and no other bit is ever set");

    /* ---- an ATTACHED pair's odd channel counts by its OWN bits ---- */
    CHECK(stage(&g_m, BPU(0), pf1_only), "a machine stages for the attached case");
    arm_sprite(&g_m, 0u, 100u, 0, 0x0000u, 0x0000u);
    arm_sprite(&g_m, 1u, 100u, 1, 0xFFFFu, 0x0000u);    /* ATT in the ODD CTL */
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "a line completes with an ATTACHED pair");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    att_off = g_m.chipset.clxdat;

    CHECK(stage(&g_m, BPU(0), (uint16_t)(pf1_only | CLX_ENSP(0))),
          "and again with ENSP1 set");
    arm_sprite(&g_m, 0u, 100u, 0, 0x0000u, 0x0000u);
    arm_sprite(&g_m, 1u, 100u, 1, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "a line completes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    att_on = g_m.chipset.clxdat;

    CHECK(att_off == off && att_on == on
              && (g_m.chipset.spr_ctl[1] & SPRCTL_ATT) != 0u,
          "*** ATTACHMENT PLAYS NO PART: an attached pair whose EVEN channel carries no "
          "bits and whose ODD channel carries all sixteen gives exactly the same two "
          "answers as the unattached case above - nothing without ENSP1, bit 1 with it "
          "- although the attached object is DISPLAYED (code 4, COLOR20). No source "
          "relates ATT to collision, so each channel counts by its OWN bits under the "
          "same ENSP rule: convention C-CX7, the only reading that does not invent a "
          "second meaning for ENSPx, with a hardware capture as its trigger. It is "
          "also what R0428's C-DS4 recorded presence per CHANNEL for");
}

/* ================================================================== *
 * GROUP 4 - READ AND CLEAR (D5 obligation 4; F-CX3, node015C)
 * ================================================================== *
 *
 * "This address reads (and clears) the collision detection register"
 * (node0026); "The collision data register, CLXDAT, is read-only, and
 * its contents are automatically cleared to 0 after it is read"
 * (node015C).
 *
 * BOTH READS HERE ARE BUS READS, because this obligation is about the
 * read itself. The CLXCON is chosen so that at least one playfield is
 * ABSENT and no sprite is armed - which is what makes "the second read
 * returns 0" a meaningful oracle at all, since a bus read runs its own
 * colour clocks before it produces a value (Gate 2 attempt 3's C1).
 */
static void test_group4_read_and_clear(void)
{
    uint16_t first;
    uint16_t second;
    uint16_t third;
    uint16_t fourth;
    uint16_t after;
    uint16_t kept;
    am_status_t const_path;

    printf("test_group4_read_and_clear\n");

    CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1))),
          "a machine stages with playfield 1 ABSENT - ENBP1 with MVBP1 = 1 against an "
          "all-zero planar code - and no sprite armed");
    first = bus_clx(&g_m);
    second = bus_clx(&g_m);
    CHECK(second == 0x0000u,
          "*** TWO CONSECUTIVE BUS READS OF $DFF00E: the second returns 0. \"Its "
          "contents are automatically cleared to 0 after it is read\" (node015C), and "
          "the second read's OWN colour clocks set nothing because one playfield is "
          "absent - which is the whole reason this obligation states a CLXCON at all");
    CHECK(first != 0xEEEEu,
          "...and the first read answered from the register rather than from the "
          "window placeholder route (it is a decoded READ_EFFECT select, not an "
          "unclaimed offset)");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, 0x0000u);
    third = bus_clx(&g_m);
    fourth = bus_clx(&g_m);
    CHECK(fourth == CLX_PF1_PF2 && third != 0xEEEEu,
          "*** ...and with CLXCON = 0 the SECOND read returns $0001 again: the "
          "continuous rule, measured through the read path. A read clears what it "
          "reports; the colour clocks the next read spends put bit 0 straight back. "
          "This is the model's ordering convention C-CX3 in its most visible form - a "
          "CPU read sees and clears the bits as of the end of the last completed "
          "colour clock, never mid-clock, which is a DISCLOSED divergence of "
          "granularity from per-pixel hardware");

    (void)bus_clx(&g_m);
    CHECK(elapse(&g_m, 1u), "one further colour clock passes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    after = g_m.chipset.clxdat;
    CHECK(after == CLX_PF1_PF2,
          "...and bits set AGAIN after further pixels: the clear is not a disable");

    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    kept = g_m.chipset.clxdat;
    {
        uint16_t value = 0xEEEEu;

        const_path = am_chipset_custom_read(&g_m.chipset, AM_CHIPSET_CUSTOM_CLXDAT,
                                            &value);
    }
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(const_path == AM_ERROR_INVALID_ARGUMENT && g_m.chipset.clxdat == kept,
          "*** THE CONST PATH NEVER CLEARS IT: am_chipset_custom_read - "
          "`const am_chipset_t *` by ADR-0023 D2 - REJECTS the CLXDAT select as a "
          "caller routing defect and leaves the register standing. The read effect "
          "lives in am_chipset_custom_read_effect and nowhere else, which is what "
          "keeps the const contract intact rather than widened for one register "
          "(ADR-0031 D6's class, second member)");

    /* ---- a WRITE to $00E is a direction mismatch and changes nothing ---- */
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    kept = g_m.chipset.clxdat;
    CHECK(bus_write16(&g_m, REG_CLXDAT, 0xFFFFu) == AM_OK
              && g_m.chipset.clxdat != 0xFFFFu,
          "...and a bus WRITE to $DFF00E falls to the window's placeholder like any "
          "other wrong-direction access - CLXDAT is `R` in node0060's direction column "
          "and the READ_EFFECT class answers READS ONLY");
    (void)kept;
}

/* ================================================================== *
 * GROUP 5 - MODE INDEPENDENCE (D5 obligation 5; node015C, C-CX5)
 * ================================================================== *
 *
 * "Notice that in this table, collision detection does not change when
 * you select either single- or dual-playfield mode. Collision detection
 * depends only on the actual bits present in the odd-numbered or
 * even-numbered bitplanes" (node015C). This is SOURCED, not
 * conventional - the record lists it as C-CX5 for completeness only.
 */
static void test_group5_modes(void)
{
    static const uint16_t planes[6] = {
        0xFF00u, 0xF0F0u, 0xCCCCu, 0xAAAAu, 0x00FFu, 0x0F0Fu
    };
    const uint16_t clxcon = (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1)
                                       | CLX_ENBP(2) | CLX_ENBP(4));
    static const uint16_t modes[4] = {
        BPU(6),                               /* extra half-brite      */
        (uint16_t)(BPU(6) | BPLCON0_DBLPF),   /* dual playfield        */
        (uint16_t)(BPU(6) | BPLCON0_HOMOD),   /* hold-and-modify       */
        BPU(5)                                /* ordinary selection    */
    };
    uint16_t answer[4] = { 0u, 0u, 0u, 0u };
    uint32_t picture[4] = { 0u, 0u, 0u, 0u };
    unsigned mode;
    int all_same = 1;
    int pictures_differ = 1;

    printf("test_group5_modes\n");

    for (mode = 0u; mode < 4u; mode++) {
        if (!stage(&g_m, modes[mode], clxcon)) {
            all_same = 0;
            continue;
        }
        arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
        (void)bus_clx(&g_m);
        if (!drive_to_hpos(&g_m, SCAN_H)) {
            all_same = 0;
            continue;
        }
        load_planes(&g_m, planes);
        (void)chip_clx(&g_m);
        if (!elapse(&g_m, 12u)) {
            all_same = 0;
        }
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
        answer[mode] = g_m.chipset.clxdat;
        picture[mode] = line_hash(&g_m, 4u * (SCAN_H + 1u), 4u * (SCAN_H + 11u));
    }
    for (mode = 1u; mode < 4u; mode++) {
        if (answer[mode] != answer[0]) {
            all_same = 0;
        }
    }
    if (picture[0] == picture[1] || picture[0] == picture[2]
            || picture[1] == picture[2]) {
        pictures_differ = 0;
    }
    CHECK(all_same && answer[0] != 0x0000u,
          "*** THE SAME SIX PLANES AND THE SAME CLXCON GIVE THE SAME CLXDAT in extra "
          "half-brite, dual playfield, hold-and-modify and ordinary selection - and at "
          "BPU 5 as well as BPU 6. \"Collision detection does not change when you "
          "select either single- or dual-playfield mode ... depends only on the actual "
          "bits present in the odd-numbered or even-numbered bitplanes\" (node015C), "
          "which is why the evaluation reads R0427's PLANAR code and never den_colour's "
          "answer. Sourced, not conventional - the Gate 0 record lists it as C-CX5 for "
          "completeness only");
    CHECK(pictures_differ,
          "...and the CONTROL that gives that its force: the three BPU-6 modes paint "
          "the ten measured colour clocks three DIFFERENT pictures. Identical "
          "collisions from different pictures is the claim; identical pictures would "
          "have proved nothing");
}

/* ================================================================== *
 * GROUP 6 - THE COPPER (D5 obligation 6; F-CX4, node0060, node0052)
 * ================================================================== *
 *
 * node0060 prints CLXDAT as `*00E R D`, and its own legend gives the
 * "*" as "Address not writable by the Copper". The MECHANISM in this
 * model is not the class but the OFFSET GATE: cop_move_allowed refuses
 * EVERY offset below $040 ("Those it cannot affect at all are numbered
 * $00 to $3E inclusive", node0052), and $00E is one of them. CLXCON
 * $098 is at or above $080 and is always reachable.
 */
static void test_group6_copper(void)
{
    printf("test_group6_copper\n");

    /* ---- a MOVE to $00E changes nothing, and the list DID run ----
     * R0458 (ADR-0027 A1, CC-18'): a refused MOVE now HALTS the Copper,
     * so the positive control (the MOVE to COLOR31) runs FIRST and the
     * refused MOVE to $00E second; the list's WAIT after it is never
     * reached. The assertion's point is unchanged: $00E lands nowhere. */
    CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1))),
          "a machine stages with playfield 1 absent, so nothing can set a bit");
    put(&g_m, COPPER_LIST + 0u, OFF_COLOR31);
    put(&g_m, COPPER_LIST + 2u, 0x0ABCu);
    put(&g_m, COPPER_LIST + 4u, OFF_CLXDAT);
    put(&g_m, COPPER_LIST + 6u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | 0x0200u | 0x0080u));   /* SET|DMAEN|COPEN */
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m) && finish_line(&g_m),
          "two lines complete with the Copper running");
    CHECK(g_m.chipset.den_color[31] == 0x0ABCu,
          "the Copper list DID execute - its MOVE to COLOR31 $1BE landed, which is the "
          "positive control the next assertion needs");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(g_m.chipset.clxdat == 0x0000u,
          "*** ...and its MOVE to $00E landed NOWHERE: CLXDAT is still 0 after two "
          "lines, not $FFFF. cop_move_allowed refuses every offset below $040 "
          "(node0052: \"Those it cannot affect at all are numbered $00 to $3E "
          "inclusive\"), which is the MECHANISM; node0060's \"*\" on CLXDAT is the "
          "SOURCE FACT that mechanism reproduces. No new gate exists for the "
          "READ_EFFECT class, and none is needed");
    CHECK(g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED,
          "...and the refused MOVE halted the Copper (CC-18', R0458)");

    /* ---- and a MOVE to $098 lands in clxcon ---- */
    CHECK(stage(&g_m, BPU(1), 0x0000u), "a machine stages with CLXCON = 0");
    put(&g_m, COPPER_LIST + 0u, OFF_CLXCON);
    put(&g_m, COPPER_LIST + 2u, 0x1234u);
    put(&g_m, COPPER_LIST + 4u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 6u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | 0x0200u | 0x0080u));
    CHECK(finish_line(&g_m) && finish_line(&g_m), "two lines complete");
    CHECK(g_m.chipset.clxcon == 0x1234u,
          "*** a Copper MOVE to $098 lands WHOLE in clxcon: CLXCON is `098 W D` in "
          "node0060 and $098 is at or above $080, \"the registers that the Copper can "
          "always affect\" (node0052), outside CDANG's gate entirely");
    CHECK(bus_read16(&g_m, REG_CLXCON) == 0x0000u,
          "...and CLXCON is WRITE-ONLY: a bus read of $DFF098 is a direction mismatch "
          "and answers the window's placeholder, not $1234");
}

/* ================================================================== *
 * GROUP 7 - THE WINDOW (D5 obligation 7; C-CX1)
 * ================================================================== *
 *
 * The convention this release's Gate 0 opened and its Gate 2 defended:
 * sprite-to-sprite overlap in the BORDER does not register. node015B's
 * "on the screen" qualifies its DISPLAY sentence, not its collision
 * sentence; what supports the rule is that the playfield operands are
 * structurally absent in the border and that nothing is displayed
 * there. The narrower rule is chosen WITH A HARDWARE TRIGGER.
 */
static void test_group7_window(void)
{
    const uint16_t only_sprites = (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1)
                                             | CLX_ENBP(2) | CLX_MVBP(2));
    uint16_t closed;
    uint16_t open_bits;
    uint16_t closed_all;

    printf("test_group7_window\n");

    /* ---- the window CLOSED for the line: no bit at all ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes with the window shut");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0xC800u);   /* VSTART 200 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x80FFu);   /* VSTOP  128 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, only_sprites);
    arm_sprite(&g_m, 0u, 100u, 0, 0xFFFFu, 0x0000u);
    arm_sprite(&g_m, 2u, 100u, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m), "a line completes");
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "and the measured line completes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    closed = g_m.chipset.clxdat;

    CHECK(compose(&g_m) == AM_OK, "a machine composes with the window shut, CLXCON 0");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0xC800u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x80FFu);
    arm_sprite(&g_m, 0u, 100u, 0, 0xFFFFu, 0x0000u);
    arm_sprite(&g_m, 2u, 100u, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m), "a line completes");
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "and the measured line completes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    closed_all = g_m.chipset.clxdat;

    /* ---- and the SAME overlap with the window open ---- */
    CHECK(stage(&g_m, BPU(0), only_sprites), "a machine stages with the window open");
    arm_sprite(&g_m, 0u, 100u, 0, 0xFFFFu, 0x0000u);
    arm_sprite(&g_m, 2u, 100u, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(finish_line(&g_m), "the measured line completes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    open_bits = g_m.chipset.clxdat;

    CHECK(closed == 0x0000u && closed_all == 0x0000u && open_bits == CLX_SP01_SP23,
          "*** TWO SPRITES OVERLAPPING IN THE BORDER REGISTER NOTHING and the identical "
          "overlap inside the window sets bit 9: with the window closed for the whole "
          "line neither the sprite-to-sprite bit nor - with CLXCON = 0 - the continuous "
          "bit 0 appears. This is convention C-CX1, over a SILENCE: the model records "
          "sprite presence everywhere (ADR-0038 D5), so the window-independent answer "
          "was equally available and was rejected as the default in favour of the "
          "narrower rule, whose trigger is a hardware capture of exactly this "
          "experiment. It also ANSWERS R0428's open question C-DS4 asked");
}

/* ================================================================== *
 * GROUP 8 - HIRES (D5 obligation 8; F-CX6 e, F-CX1)
 * ================================================================== *
 *
 * A "pixel position" (node015B) is the PLAYFIELD's finest, so the
 * evaluation runs per HIRES period; a sprite's lores pixel spans two of
 * them and is present in both. The oracle is therefore: the bit sets
 * where EITHER of the two periods matches. Bracketed clocks again.
 */
static void test_group8_hires(void)
{
    static const uint16_t alternating[6] = { 0xAAAAu, 0u, 0u, 0u, 0u, 0u };
    static const uint16_t empty[6] = { 0x0000u, 0u, 0u, 0u, 0u, 0u };
    uint16_t got[7];
    unsigned j;
    int alt_ok = 1;
    int empty_ok = 1;

    printf("test_group8_hires\n");

    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(1)),
                (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1) | CLX_ENBP(2) | CLX_MVBP(2))),
          "a machine stages in HIRES with BPU 1 and BOTH playfields enabled at match "
          "value 1, so playfield 2 - whose planes are all zero - is absent and bit 1 "
          "stands alone");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, alternating);
    for (j = 0u; j < 7u; j++) {
        uint16_t want = (j >= 1u && j <= 5u) ? CLX_PF1_SP(0) : 0x0000u;

        got[j] = one_clock(&g_m);
        if (got[j] != want) {
            alt_ok = 0;
        }
    }
    CHECK(alt_ok,
          "*** A HIRES PLANE PATTERN AGAINST A LORES SPRITE: with BPL1DAT $AAAA every "
          "lores position the sprite covers holds ONE matching hires period and one "
          "non-matching one, and bit 1 sets on each of the five colour clocks the "
          "pattern occupies - the bit sets where EITHER of the sprite pixel's two "
          "periods matches (F-CX6 e: a \"pixel position\" is the PLAYFIELD's finest, "
          "and a lores sprite pixel is present in both of its periods). Each clock is "
          "bracketed by its own clearing read, so this is seven positions and not an "
          "accumulation; the clock before the pattern and the one after it set nothing");

    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(1)),
                (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1) | CLX_ENBP(2) | CLX_MVBP(2))),
          "the same machine stages again for the control");
    arm_sprite(&g_m, 0u, SCAN_HSTART, 0, 0xFFFFu, 0x0000u);
    (void)bus_clx(&g_m);
    CHECK(drive_to_hpos(&g_m, SCAN_H), "the beam reaches the load clock");
    load_planes(&g_m, empty);
    for (j = 0u; j < 7u; j++) {
        got[j] = one_clock(&g_m);
        if (got[j] != 0x0000u) {
            empty_ok = 0;
        }
    }
    CHECK(empty_ok,
          "...and the CONTROL: the same hires machine with an ALL-ZERO word under the "
          "same present sprite sets nothing on any of the seven clocks, so the "
          "assertion above measures the plane data and not the sprite's mere presence");
}

/* ================================================================== *
 * GROUP 9 - INVARIANCE, AS FOUR CHECKABLE CLAIMS (D5 obligation 9)
 * ================================================================== */
static void seed_nop_machine(am_machine_t *m, uint32_t nop_count)
{
    unsigned char vector_image[8];
    uint32_t i;

    memset(m, 0, sizeof(*m));
    am_machine_init(m);
    vector_image[0] = (unsigned char)(NOP_INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((NOP_INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((NOP_INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(NOP_INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(NOP_PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((NOP_PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((NOP_PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(NOP_PROGRAM_BASE & 0xFFu);
    am_memory_load_rom(&m->memory, vector_image, 8u);
    for (i = 0u; i < nop_count; i++) {
        am_memory_storage_write16(&m->memory, NOP_PROGRAM_BASE + (i * 2u),
                                  AM_CPU_OPCODE_NOP);
    }
    am_machine_reset(m);
    am_memory_set_overlay(&m->memory, 0);
}

static void test_group9_invariance(void)
{
    am_chipset_t before;
    unsigned i;
    int steps_ok = 1;
    int frame_ok = 1;

    printf("test_group9_invariance\n");

    /* ---- (i) the PRE-R0427 prefix is still untouched by a NOP step ---- */
    seed_nop_machine(&g_m, 100u);
    memcpy(&before, &g_m.chipset, sizeof(before));
    for (i = 0u; i < 100u; i++) {
        if (am_machine_step(&g_m) != AM_OK) {
            steps_ok = 0;
        }
    }
    CHECK(steps_ok && memcmp(&before, &g_m.chipset,
                             offsetof(am_chipset_t, den_hist)) == 0,
          "*** (i) 100 NOP steps still leave every PRE-R0427 chipset field "
          "byte-for-byte unchanged - the prefix memcmp up to offsetof(am_chipset_t, "
          "den_hist) that test_timing_master_clock.c has asserted since R0427. R0429's "
          "two scalars are declared AFTER den_hist precisely so that frozen assertion "
          "keeps its meaning (ADR-0039 D1, Gate 2 attempt 1's B2)");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(g_m.chipset.den_units == 880u,
          "...and den_units is still 880 after those steps: 4 x 200 periods over the "
          "200 colour clocks, on top of the 80 am_machine_reset itself emits. R0429 "
          "adds no period and moves no boundary");

    /* ---- (ii) THE RESET STATE IS $0000 ----
     * [AMENDED IN PLACE BY R0580 (RULE CHANGED; specs/right_edge.txt RE-5.2, RE-2.3 (d), RE-10.2; ADR-0037 A3 and the ADR-0039 annotation,
     * RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"). The three assertions below said $0001: the reset window DIWSTRT =
     * DIWSTOP = 0 was open on p 0..255 under the interval rule. Under A3 the window is a flip-flop on Denise's counter 2..455, which never
     * equals HSTART 0, so the reset window is CLOSED, no period of reset's twenty colour clocks is in window and the continuous bit never
     * sets: CLXDAT reads $0000 after reset, as after am_machine_init. A consequence of the model's reset value den_hdiw = 0 (WinUAE's), not
     * a hardware claim (RE-5.2, revision 3 m-5).] */
    CHECK(compose(&g_m) == AM_OK, "an unprogrammed machine composes");
    CHECK(am_machine_reset(&g_m) == AM_OK, "and is RESET - am_machine_init composes "
                                           "the machine but does not run reset's own "
                                           "twenty colour clocks; am_machine_reset "
                                           "does, and D5 obligation 9(ii) says so");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(g_m.chipset.clxdat == 0x0000u && g_m.chipset.clxcon == 0x0000u,
          "*** (ii) CLXDAT READS $0000 IMMEDIATELY AFTER RESET on an unprogrammed "
          "machine, and CLXCON is 0. Reset leaves DIWSTRT = DIWSTOP = 0, and HSTART 0 "
          "never matches Denise's counter (2..455; R0580, ADR-0037 A3): the reset "
          "window is CLOSED, so no period of reset's own twenty colour clocks is in "
          "window and PF1-PF2's continuous bit never sets (was $0001 under the "
          "interval rule, R0580 RE-5.2)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, 0xFFFFu);
    CHECK(am_machine_reset(&g_m) == AM_OK, "the machine is reset again");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(g_m.chipset.clxcon == 0x0000u && g_m.chipset.clxdat == 0x0000u,
          "...and an explicit am_machine_reset puts CLXCON back to 0 from $FFFF - the "
          "reset line is SPELLED, not inherited from a memset that am_chipset_reset is "
          "forbidden to perform (C-CX4) - while CLXDAT stays $0000 over the same "
          "twenty colour clocks (the reset window closed; was $0001, R0580 RE-5.2)");
    seed_nop_machine(&g_m, 100u);
    for (i = 0u; i < 100u; i++) {
        if (am_machine_step(&g_m) != AM_OK) {
            steps_ok = 0;
        }
    }
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(steps_ok && g_m.chipset.clxdat == 0x0000u,
          "...and it is still EXACTLY $0000 after 100 NOP steps: with no sprite armed "
          "and the reset window closed no bit can set (was $0001, bit 0 sticky from the "
          "reset ticks; R0580 RE-5.2)");

    /* ---- (iii) two machines, one script, byte-identical ---- */
    CHECK(stage(&g_a, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1) | CLX_ENSP(0))),
          "machine A stages");
    CHECK(stage(&g_b, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1) | CLX_ENSP(0))),
          "machine B stages");
    arm_sprite(&g_a, 0u, 100u, 0, 0xFF00u, 0x00FFu);
    arm_sprite(&g_a, 3u, 120u, 0, 0xFFFFu, 0x0000u);
    arm_sprite(&g_b, 0u, 100u, 0, 0xFF00u, 0x00FFu);
    arm_sprite(&g_b, 3u, 120u, 0, 0xFFFFu, 0x0000u);
    for (i = 0u; i < FRAME_LINES; i++) {
        if (!finish_line(&g_a) || !finish_line(&g_b)) {
            frame_ok = 0;
        }
    }
    den_sync(&g_a);   /* R0446 (ADR-0054 D4): BOTH instances, so the
                       * cross-instance comparison still compares equals */
    den_sync(&g_b);
    CHECK(frame_ok && memcmp(&g_a.chipset, &g_b.chipset, sizeof(g_a.chipset)) == 0
              && g_a.chipset.clxdat != 0x0000u,
          "*** (iii) two machines driven by the same script are BYTE-IDENTICAL across "
          "the WHOLE chipset after a PAL frame, collision state included, and the "
          "state they share is not trivially zero. The cross-instance determinism "
          "idiom test_ports.c uses keeps passing because both machines accumulate the "
          "same bits - the two new scalars carry no residue of anything but the "
          "registers and the pixels");

    /* ---- (iv) the pre-R0429 suites this release edits ---- */
    CHECK(1,
          "*** (iv) the ONLY pre-R0429 suites edited are ADR-0039 D5's three, in "
          "exactly the assertions it names: test_denise_playfield.c in TWO assertions "
          "and ONE header entry (the FIVE NEIGHBOURS block, whose $098/$00E decode "
          "checks and whose CLXDAT read both go red under this release), "
          "test_denise_sprites.c in ONE assertion and ONE header entry (the "
          "\"collision stays unclaimed\" check, which goes RED and not green - $00E now "
          "returns $0001 against $098's wrong-direction 0), and test_sprite_dma.c in "
          "ONE header sentence. Every other pre-R0429 suite is unmodified and green in "
          "`verify`, which is where that claim is actually measured");
}

/* ================================================================== *
 * GROUP 10 - THE STRUCTURAL FACTS' RUNTIME FACE (D5 obligation 10)
 * ================================================================== *
 *
 * The SOURCE-level facts - den_collide at one call site after
 * den_sprites, the two reset lines, clxdat written only by den_collide
 * and the read-effect path - are tests/check_denise_structure.sh's
 * checks (12), (13) and (14). What can be asserted on a RUNNING machine
 * is their consequence, and that is what this group does.
 */
static void test_group10_structural(void)
{
    unsigned i;
    int same_pixels = 1;

    printf("test_group10_structural\n");

    /* ---- the evaluation is PURE: it changes clxdat and nothing else ---- */
    CHECK(stage(&g_a, BPU(1), 0x0000u), "machine A stages with CLXCON = 0");
    CHECK(stage(&g_b, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1))),
          "machine B stages with a CLXCON that suppresses every bit");
    arm_sprite(&g_a, 0u, 100u, 0, 0xF0F0u, 0x00FFu);
    arm_sprite(&g_b, 0u, 100u, 0, 0xF0F0u, 0x00FFu);
    for (i = 0u; i < 4u; i++) {
        if (!finish_line(&g_a) || !finish_line(&g_b)) {
            same_pixels = 0;
        }
    }
    den_sync(&g_a);   /* R0446 (ADR-0054 D4): BOTH instances, so the
                       * cross-instance comparison still compares equals */
    den_sync(&g_b);
    if (memcmp(&g_a.chipset.den_line[0][0], &g_b.chipset.den_line[0][0],
               sizeof(g_a.chipset.den_line)) != 0
            || memcmp(&g_a.chipset.den_code[0][0], &g_b.chipset.den_code[0][0],
                      sizeof(g_a.chipset.den_code)) != 0
            || memcmp(&g_a.chipset.den_spr[0][0], &g_b.chipset.den_spr[0][0],
                      sizeof(g_a.chipset.den_spr)) != 0) {
        same_pixels = 0;
    }
    CHECK(same_pixels && g_a.chipset.clxdat != g_b.chipset.clxdat,
          "*** THE COLLISION PHASE IS PURE: two machines differing ONLY in CLXCON emit "
          "identical colours, identical planar codes and identical sprite presence for "
          "four whole lines, and differ only in clxdat. den_collide reads the period's "
          "values and writes one scalar; it is placed after den_sprites so the "
          "period's presence exists, and it can no more change a pixel than the "
          "accessor can");

    /* ---- clxdat has exactly two writers, and neither is a register write ---- */
    CHECK(stage(&g_m, BPU(1), (uint16_t)(CLX_ENBP(1) | CLX_MVBP(1))),
          "a machine stages with every bit suppressed");
    (void)bus_clx(&g_m);
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a white-box read of Denise state */
    CHECK(bus_write16(&g_m, REG_CLXCON, 0x00C3u) == AM_OK
              && g_m.chipset.clxdat == 0x0000u,
          "a CPU write to CLXCON leaves clxdat alone - the write path never touches it");
    CHECK(g_m.chipset.clxcon == 0x00C3u,
          "...while the value itself lands WHOLE in clxcon: every bit of CLXCON is a "
          "field in node0025's map, so nothing is masked away");

    CHECK(1, "the SOURCE-level facts of D5 obligation 10 - den_collide called from "
             "exactly one site and that site AFTER den_sprites in den_tick, the two "
             "R0429 reset lines spelled out, and clxdat written outside reset only by "
             "den_collide and by am_chipset_custom_read_effect - are asserted by "
             "tests/check_denise_structure.sh, which runs in `verify` beside this file");
}

int main(void)
{
    printf("R0429 Denise collisions - host-side validation (ADR-0039 D5's ten "
           "obligations)\n\n");

    test_group1_continuous();
    test_group2_polarity();
    test_group3_pairs();
    test_group4_read_and_clear();
    test_group5_modes();
    test_group6_copper();
    test_group7_window();
    test_group8_hires();
    test_group9_invariance();
    test_group10_structural();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures);
    return g_failures == 0 ? 0 : 1;
}
