/*
 * test_denise_playfield.c
 *
 * Host-Side Automated Validation for R0427 - Custom Chipset: DENISE,
 * THE PLAYFIELD SERIALIZER, THE COLOUR TABLE AND THE DISPLAY
 * REPRESENTATION (ADR-0037, RATIFIED by Francesco 2026-09-03 after four
 * blind Opus Gate 2 attempts). Same tiny, dependency-free [PASS]/[FAIL]
 * style as every other test file here.
 *
 * THE TWELVE GROUPS BELOW ARE ADR-0037 D8's TWELVE GATE 4 OBLIGATIONS,
 * one group each, in D8's own order - and the mapping is stated in
 * releases/R0427_Denise_Playfield/specs/denise_playfield_implementation.md
 * Sec S-9. Obligation 12 (the structural checks) is
 * tests/check_denise_structure.sh, not this file, because it is a
 * grep-level check on the SOURCE and not on a running machine
 * (check_bus_discipline.sh's and check_blitter_structure.sh's own
 * shape); group 12 here asserts the RUNTIME consequences of the same
 * facts and names the script.
 *
 * WHAT IS UNDER TEST. Denise is the model's FIRST PIXEL-PRODUCING
 * participant, and four genuinely new shapes ride with it - every
 * assertion below is about one of them:
 *
 *   WORK THAT SCALES WITH     four hires pixel periods per colour
 *   PIXELS, NOT SLOTS         clock, six planes shifted and tapped in
 *                             each (ADR-0037 D3)
 *   A NEW KIND OF MACHINE     the Display Representation: the last
 *   STATE                     completed scan line, double-buffered,
 *                             12-bit colour AND six-bit planar code per
 *                             period, read through one accessor (D5)
 *   ONE MECHANISM FOR TWO     the per-plane history register, tapped at
 *   FACTS                     6 + 2*d - F-DN7's fetch-to-display
 *                             latency and BPLCON1's scroll (D3 step 3)
 *   THE FIRST DIRECT CROSS-   bpl_tick's plane-1 landing calls den_load,
 *   ENGINE CALL               because node0023's trigger is an EVENT and
 *                             a per-colour-clock flag would merge two of
 *                             them (D6, C-DN7)
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   1. THE THREE EXECUTABLE LISTINGS OF CHAPTER 3, RUN AS PROGRAMS on
 *      the model's own 68000 (group 1): lores_playfield.asm (node02CC),
 *      hires_playfield.asm (node02CD), HAM_playfield.asm (node02D1).
 *      Commodore wrote them, the manual prints them, they run on real
 *      hardware, and nothing in them was authored here. They are the
 *      strongest oracle in the release.
 *   2. THE MANUAL'S OWN FIGURES AND TABLES, quoted at the assertion that
 *      rests on them: Figure 3-4's four columns; Tables 3-10/3-11/3-12's
 *      dual-playfield codes; Figure 3-12's both-transparent legend;
 *      Table 3-19's four HAM control codes; Table 3-17's five-bit
 *      selection; node0098's EHB; Figure 3-24's scroll; node0072's
 *      8.5/4.5 colour clocks; node006F/node0071's window arithmetic.
 *   3. AN INDEPENDENT GENERATOR for the HAM listing's whole line,
 *      written from the Gate 0 record's F-DN11 TEXT and reading the
 *      bitplane bytes out of chip RAM - not from `den_colour`.
 *   4. ADR-0037's own decisions D1-D7. Where a decision is a CONVENTION
 *      (C-DN1 .. C-DN10) or a RENDERING the ADR's text needed to compile
 *      at all, the assertion SAYS SO in its own message, so the
 *      divergence stays visible in the test output and not only in a
 *      document.
 *
 * THE PERIOD INDEX, once, because every assertion below uses it. The
 * Display Representation has ONE ENTRY PER HIRES PIXEL PERIOD, four per
 * colour clock, and on a line that starts at hpos 0 the entry index is
 * u = 4*hpos + q for q = 0..3. Its LORES POSITION is exactly u / 2 -
 * which is D3 step 4's p = 2*hpos + (q >= 2), written the short way. So
 * the standard window's HSTART $81 = lores 129 opens at u = 258, and a
 * lores pixel is the period pair (2p, 2p+1).
 *
 * WHAT IS DELIBERATELY NOT ASSERTED:
 *
 *   - ANY SPRITE PIXEL OR PRIORITY. R0428's (ADR-0037 D9). The
 *     representation here shows the playfield alone, which is exactly
 *     what a machine with no sprites armed displays. COLLISION is
 *     CLAIMED at R0429 (ADR-0039 D2): group 12 asserts that $098 and
 *     $00E now DECODE, and what they do is
 *     tests/machine/test_denise_collisions.c's.
 *   - ANY ECS BEHAVIOUR. BPLCON3 $106, DIWHIGH $1E4 and DENISEID $07C
 *     stay on the window's placeholder (Roadmap Sec 12); group 12
 *     asserts that they DO, which is what keeps the extension additive.
 *   - REGISTER READ-BACK of the thirty-four new write-only registers.
 *     They are write-only in node0060's own direction column (F-DN4:
 *     "Only by looking at the screen can you find out the contents of
 *     each color register"), and C-BL10 leaves read-back to the window
 *     placeholder's owner.
 *   - INTERLACE TIMING ITSELF. R0431's (ADR-0040), and it is asserted
 *     there: the field alternation, the NTSC line flop, the four-field
 *     pattern and both arms of node02CD's own LOF protocol. What this
 *     suite carries since R0431 is a CLAIM CORRECTION (ADR-0040 D6):
 *     the hires listing writes BPLCON0 $9204, LACE included, so its
 *     fields alternate and its two arms both execute - the assertions
 *     below read LOF and check the arm it selects, where R0427 asserted
 *     "LOF = 0, PERMANENTLY (interpretation I-6)" and recorded the
 *     LOF = 1 arm as unreachable.
 *   - PHYSICAL VIDEO OUTPUT. The Platform Output milestone consumes
 *     am_chipset_display_line; this release does not put a pixel on a
 *     pin.
 *   - BARE-METAL TARGET VALIDATION. R0427 is host-side only, and any
 *     target step is Francesco's alone.
 *
 * PAL IS THE PROFILE THROUGHOUT except where group 11 says otherwise
 * (am_machine_init's own): 227 CCK per line, 312 lines, so hpos runs
 * $00-$E2 and a full line publishes 908 periods.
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
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * R0518 (ADR-0066, ratified 2026-10-03): the new machine is PAL only and
 * REFUSES the NTSC profile at am_machine_init_with_profile. The NTSC bodies
 * of this suite are kept in place behind AM_R0518_NTSC_ADMITTED (0) so that
 * a Roadmap revision admitting NTSC restores them by flipping one switch;
 * until then each one is replaced by the refusal it now meets. The NTSC
 * behaviour they measured is the Frozen Reference's (reference/), unchanged.
 * Residual R-DN5 in SCANLINE_SKELETON_MILESTONE_STATE.md.
 */
#ifndef AM_R0518_NTSC_ADMITTED
#define AM_R0518_NTSC_ADMITTED 0
#endif


/* R0518 (ADR-0066 R-DN2): the Denise image is replayed from the line record,
 * so a read of it from outside the model goes through the test-only
 * continuation first - the discipline R0446's sync had, one level down. */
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
 * The THIRTY-FOUR addresses this release adds (ADR-0037 D2), spelled as
 * literals from node0060's own address table: a test that imports its
 * oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_BPLCON0  0x00DFF100u
#define REG_BPLCON1  0x00DFF102u
#define REG_BPLCON2  0x00DFF104u
#define REG_BPLCON3  0x00DFF106u   /* ECS - stays the placeholder */
#define REG_DIWHIGH  0x00DFF1E4u   /* ECS - stays the placeholder */
#define REG_DENISEID 0x00DFF07Cu   /* ECS - absent on the 8362 */
#define REG_CLXCON   0x00DFF098u   /* collision - R0429 */
#define REG_CLXDAT   0x00DFF00Eu   /* collision - R0429 */
#define REG_COLOR(n) (0x00DFF180u + 2u * (uint32_t)(n))
#define REG_DIWSTRT  0x00DFF08Eu
#define REG_DIWSTOP  0x00DFF090u
#define REG_DDFSTRT  0x00DFF092u
#define REG_DDFSTOP  0x00DFF094u
#define REG_BPLDAT(n) (0x00DFF110u + 2u * (uint32_t)(n))
#define REG_RESERVED 0x00DFF1F6u   /* node0060's RESERVED block $1E6-$1FC */

/* Copper MOVE destinations are OFFSETS (IR1 bits 8-1, F-CP2). */
#define OFF_COLOR01  0x0182u
#define OFF_BPLCON1  0x0102u
#define OFF_BPL1DAT  0x0110u

/* F-AG5's Table 7-6, transcribed. */
#define DMACON_SET   0x8000u
#define DMACON_DMAEN 0x0200u
#define DMACON_BPLEN 0x0100u
#define DMACON_COPEN 0x0080u
#define DMACON_SPREN 0x0020u
#define DMACON_BLTEN 0x0040u

/* node0022's BPLCON0 map, transcribed (F-DN2). */
#define BPLCON0_HIRES 0x8000u
#define BPLCON0_HOMOD 0x0800u
#define BPLCON0_DBLPF 0x0400u
#define BPLCON0_COLOR 0x0200u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))

/* node0022's BPLCON2 map (F-DN3). */
#define BPLCON2_PF2PRI 0x0040u

/* PAL: 227 CCK per line, 312 lines. */
#define LINE_CCK     227u
#define FRAME_LINES  312u

/* Chip-RAM layout. */
#define COPPER_PARK  0x00002800u
#define COPPER_LIST  0x00002000u
#define PLANE_BASE   0x00030000u
#define SPR_DATA     0x00003000u

/* The reset posture the three listings boot from. */
#define INITIAL_SSP  0x00020000u
#define PROGRAM_BASE 0x00010000u
#define HALT_ADDR    0x0001F000u

/* ------------------------------------------------------------------ *
 * Harness - the R0426 suite's own helpers, reused unchanged in shape.
 * ------------------------------------------------------------------ */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

#if AM_R0518_NTSC_ADMITTED   /* R0518: its one caller is the NTSC block */
static void compose_profile(am_machine_t *m, const am_machine_profile_t *profile)
{
    memset(m, 0, sizeof(*m));
    (void)am_machine_init_with_profile(m, profile);
    (void)am_machine_reset(m);
}
#endif

/*
 * The two write paths, exactly as every chipset suite since R0410 uses
 * them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a serializer can be loaded at an exactly
 *                  known colour clock. Every timing assertion needs it.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 12 drives all
 *                  thirty-four new addresses with it, in both
 *                  directions, and the three listings of group 1 reach
 *                  them through the 68000 itself.
 */
static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

/*
 * R0446 (ADR-0054 D4) - THE OBSERVATION SYNC, and it is a TEST-LAYER
 * helper for a reason.
 *
 * Since the deferred Denise, den_tick's per-clock work runs at the first
 * OBSERVATION after its clock rather than at the clock itself. A program
 * cannot tell - every path it can read flushes internally - but this
 * suite is not a program: it reads Denise's pipeline state directly out
 * of am_chipset_t, which is exactly the population D4 puts outside the
 * contract and hands this entry point. Every direct read below is
 * preceded by one of these.
 *
 * A sync is OBSERVATIONALLY NEUTRAL (D1: replaying [a,b) then [b,c) is
 * replaying [a,c)), so no assertion in this suite is weakened by it, and
 * the goldens it does not touch are unaffected.
 */
static void den_sync(am_machine_t *m)
{
    (void)am_machine_denise_continue(m);
}

static am_status_t bus_write16(am_machine_t *m, uint32_t address, uint16_t value)
{
    return am_memory_write16(&m->memory, address, value);
}

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;     /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

/* One word into chip RAM through the UNTIMED storage path, so laying
 * out a bitplane costs no machine time. */
static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE) - the
 * R0411 idiom every chipset suite since has used, and it matters more
 * here than anywhere: a Copper running from PC 0 through whatever chip
 * RAM holds could MOVE into the thirty-four registers under test.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

/* Advances to the next colour clock whose hpos is `target`. */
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

/* Runs to the boundary that PUBLISHES the line the machine is on: the
 * hpos 0 of the next line, where den_tick swaps the buffers. */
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

/* Runs until the completed line is `vpos` - i.e. into line vpos + 1. */
static int run_to_completed_line(am_machine_t *m, uint16_t vpos)
{
    unsigned guard = 0u;

    while (!(m->timing.vpos == (uint16_t)(vpos + 1u)) && guard < 400u * 228u) {
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
    }
    return m->timing.vpos == (uint16_t)(vpos + 1u);
}

static am_display_line_t line_of(am_machine_t *m)
{
    am_display_line_t l;

    memset(&l, 0, sizeof(l));
    (void)am_machine_last_row(m, &l);
    return l;
}

/*
 * THE LATCH-DRIVEN PROBE, and the arithmetic in it is ADR-0037 D3's,
 * not the implementation's.
 *
 * The six latches are written at colour clock LOAD_HPOS with no machine
 * time spent, so den_load fires there. den_tick next runs at LOAD_HPOS +
 * 1, whose first hires period is 4 * (LOAD_HPOS + 1); the serializer
 * takes bit 15 there, and D3 step 3's tap reads it SIX PERIODS LATER -
 * F-DN7's 1.5 colour clocks, convention C-DN10. So the word's first
 * pixel is emitted at period 4 * (LOAD_HPOS + 1) + 6, and with a
 * BPLCON1 delay d at 2*d periods after that (C-DN9).
 */
#define LOAD_HPOS          40u
#define LOAD_FIRST_PERIOD  (4u * (LOAD_HPOS + 1u) + 6u)   /* 170 */

static void load_latches(am_machine_t *m, const uint16_t words[6])
{
    chip_write(m, AM_CHIPSET_CUSTOM_BPL2DAT, words[1]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL3DAT, words[2]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL4DAT, words[3]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL5DAT, words[4]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL6DAT, words[5]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1DAT, words[0]);   /* the trigger, last */
}

/* Loads the six latches at LOAD_HPOS, finishes the line, and returns
 * the completed line through *out_line. */
static int probe_word(am_machine_t *m, const uint16_t words[6], am_display_line_t *out_line)
{
    if (!drive_to_hpos(m, (uint16_t)LOAD_HPOS)) {
        return 0;
    }
    load_latches(m, words);
    if (!finish_line(m)) {
        return 0;
    }
    *out_line = line_of(m);
    return 1;
}

/* The period a word's pixel `k` occupies, with a delay of `d` lores
 * pixels: lores pixels are period PAIRS, hires pixels are single
 * periods (F-DN6). */
static unsigned pixel_period(unsigned k, unsigned d, int hires)
{
    return LOAD_FIRST_PERIOD + 2u * d + (hires ? k : 2u * k);
}

/*
 * The stage every latch-driven group runs on: a machine past line 0
 * (so every line is a full 908 periods and the period index is
 * 4*hpos + q), the Copper parked, and the display window WIDE OPEN -
 * DIWSTRT $0000 is HSTART 0 / VSTART 0, DIWSTOP $00FF is HSTOP 255+256
 * = 511 and VSTOP 0 with V8 forced to /V7 = 1, i.e. line 256 (F-DN8).
 * Nothing is fetched: the latches are written by hand.
 */
static int stage(am_machine_t *m, uint16_t bplcon0)
{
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
    /* Past line 0: hpos 0 of line 0 is the one colour clock no engine
     * observes, so line 0 publishes 904 periods and its indices are
     * shifted. Group 11 asserts that; every other group avoids it. */
    return finish_line(m);
}

/* ================================================================== *
 * GROUP 1 - the three chapter-3 listings, RUN AS PROGRAMS (D8.1)
 * ================================================================== *
 *
 * THE STRONGEST ORACLE IN THE RELEASE, for the reason R0426's group 7
 * was: nothing in these three programs was authored here. Commodore
 * wrote them, node02CC / node02CD / node02D1 print them, and they run on
 * real hardware.
 *
 * HOW THE WORDS BELOW WERE PRODUCED, stated because Manifest Sec 7.2
 * forbids an unexplained constant: each listing was assembled from the
 * corpus text with m68k-linux-gnu-as and the resulting .text section
 * emitted as these arrays - the R0426 procedure, unchanged. THE
 * ASSEMBLER IS A DEVELOPMENT AID AND NOT A TEST DEPENDENCY: `verify`
 * must run on a clean checkout with no m68k cross toolchain, which is
 * why the words are committed and the source sits in the comments.
 *
 * WHAT HAD TO BE SUPPLIED, and it is the same one thing R0426 recorded:
 * all three listings `include hw_examples.i` and use its symbols. THAT
 * FILE IS NOT IN THE AUTHORIZED TECHNICAL GROUND TRUTH (Manifest Sec
 * 4.3.1 admits the hardware manual, the ROM Kernel manuals and the
 * MC68000 manual - not the AmigaOS include tree), so its values are NOT
 * transcribed from memory:
 *
 *   CUSTOM      $DFF000, the custom-chip base (node0060's own table
 *               header, and ADR-0025's window).
 *   the offsets  node0060's address table, register by register.
 *   DMAF_SETCLR $8000, DMAF_MASTER $0200, DMAF_RASTER $0100,
 *               DMAF_COPPER $0080 - node0170's Table 7-6 bit map. The
 *               reading is CHECKED rather than trusted: the HAM listing
 *               prints its own DMACON value as the literal $8380, and
 *               SETCLR|COPPER|RASTER|MASTER is exactly $8380.
 *
 * THE ONE SUBSTITUTION, recorded (ADR-0037 D8.1, the R0426 D11.1
 * precedent): the lores and HAM listings end with `BRA ....` and
 * `BRA .....next stuff to do.....` - a printed ellipsis, not an
 * address, and no assembler can encode it. Both become `RTS`, which
 * returns to the harness's sentinel exactly as R0426's three listings
 * did. NOTHING ELSE was changed, added or removed; in particular the
 * hires listing's infinite VLOOP is kept AS PRINTED and the machine is
 * stepped through it rather than to a halt.
 */

/* node02CC lores_playfield.asm. Entry at word offset 0; the Copper list
 * image follows the RTS at word offset 62. */
static const uint16_t k_lores[68] = {
    0x41F9u, 0x00DFu, 0xF000u, 0x317Cu, 0x1200u, 0x0100u, 0x317Cu, 0x0000u,
    0x0102u, 0x317Cu, 0x0000u, 0x0108u, 0x317Cu, 0x0038u, 0x0092u, 0x317Cu,
    0x00D0u, 0x0094u, 0x317Cu, 0x2C81u, 0x008Eu, 0x317Cu, 0xF4C1u, 0x0090u,
    0x317Cu, 0x0F00u, 0x0180u, 0x317Cu, 0x0FF0u, 0x0182u, 0x227Cu, 0x0002u,
    0x1000u, 0x203Cu, 0xFF00u, 0xFF00u, 0x323Cu, 0x07D0u, 0x22C0u, 0x51C9u,
    0xFFFCu, 0x227Cu, 0x0002u, 0x0000u, 0x45FAu, 0x0022u, 0x22D2u, 0x0C9Au,
    0xFFFFu, 0xFFFEu, 0x6600u, 0xFFF6u, 0x217Cu, 0x0002u, 0x0000u, 0x0080u,
    0x3028u, 0x0088u, 0x317Cu, 0x8380u, 0x0096u, 0x4E75u, 0x00E0u, 0x0002u,
    0x00E2u, 0x1000u, 0xFFFFu, 0xFFFEu
};

/* node02CD hires_playfield.asm, AS PRINTED - the VLOOP never exits.
 * CHARLIST follows at word offset 84. */
static const uint16_t k_hires[103] = {
    0x41F9u, 0x00DFu, 0xF000u, 0x317Cu, 0x9204u, 0x0100u, 0x317Cu, 0x0000u,
    0x0102u, 0x317Cu, 0x0050u, 0x0108u, 0x317Cu, 0x0050u, 0x010Au, 0x317Cu,
    0x003Cu, 0x0092u, 0x317Cu, 0x00D4u, 0x0094u, 0x317Cu, 0x2C81u, 0x008Eu,
    0x317Cu, 0xF4C1u, 0x0090u, 0x317Cu, 0x000Fu, 0x0180u, 0x317Cu, 0x0FFFu,
    0x0182u, 0x43F9u, 0x0002u, 0x0000u, 0x45FAu, 0x0060u, 0x323Cu, 0x0190u,
    0x303Cu, 0x0014u, 0x22D2u, 0x51C8u, 0xFFFCu, 0x303Cu, 0x0014u, 0x588Au,
    0x0C92u, 0xFFFFu, 0xFFFFu, 0x6600u, 0x0006u, 0x45FAu, 0x003Eu, 0x51C9u,
    0xFFE4u, 0x317Cu, 0x8300u, 0x0096u, 0x3028u, 0x001Eu, 0x0240u, 0x0020u,
    0x6700u, 0xFFF6u, 0x317Cu, 0x0020u, 0x009Cu, 0x3028u, 0x0004u, 0x6A00u,
    0x000Eu, 0x217Cu, 0x0002u, 0x0000u, 0x00E0u, 0x6000u, 0xFFDCu, 0x217Cu,
    0x0002u, 0x0050u, 0x00E0u, 0x6000u, 0xFFD0u, 0x18FCu, 0x3DF0u, 0x3C66u,
    0x66D8u, 0x3C66u, 0xC0CCu, 0x667Cu, 0xC0CCu, 0x7E66u, 0xC0CCu, 0xC366u,
    0x66D8u, 0xC3FCu, 0x3DF0u, 0x0000u, 0x0000u, 0xFFFFu, 0xFFFFu
};

/* The hires listing's own CHARLIST, transcribed from node02CD - the
 * oracle's data, spelled here so the assertion does not read it back
 * out of the memory the program under test wrote. */
static const uint32_t k_charlist[8] = {
    0x18FC3DF0u, 0x3C6666D8u, 0x3C66C0CCu, 0x667CC0CCu,
    0x7E66C0CCu, 0xC36666D8u, 0xC3FC3DF0u, 0x00000000u
};

/* node02D1 HAM_playfield.asm. Entry at word offset 0; the Copper list
 * image follows the RTS at word offset 97. */
static const uint16_t k_ham[123] = {
    0x41F9u, 0x00DFu, 0xF000u, 0x317Cu, 0x6A00u, 0x0100u, 0x317Cu, 0x0000u,
    0x0102u, 0x317Cu, 0x0000u, 0x0108u, 0x317Cu, 0x0000u, 0x010Au, 0x317Cu,
    0x0038u, 0x0092u, 0x317Cu, 0x00D0u, 0x0094u, 0x317Cu, 0x2C81u, 0x008Eu,
    0x317Cu, 0xF4C1u, 0x0090u, 0x303Cu, 0x0020u, 0x43F9u, 0x00DFu, 0xF180u,
    0x32FCu, 0x0000u, 0x51C8u, 0xFFFAu, 0x303Cu, 0x07D0u, 0x227Cu, 0x0002u,
    0x1000u, 0x247Cu, 0x0002u, 0x3000u, 0x267Cu, 0x0002u, 0x5000u, 0x287Cu,
    0x0002u, 0x7000u, 0x2A7Cu, 0x0002u, 0x9000u, 0x2C7Cu, 0x0002u, 0xB000u,
    0x22FCu, 0x5555u, 0x5555u, 0x24FCu, 0x3333u, 0x3333u, 0x26FCu, 0x0F0Fu,
    0x0F0Fu, 0x28FCu, 0x00FFu, 0x00FFu, 0x2AFCu, 0xCF3Cu, 0xF3CFu, 0x2CFCu,
    0x3CF3u, 0xCF3Cu, 0x51C8u, 0xFFDAu, 0x227Cu, 0x0002u, 0x0000u, 0x45FAu,
    0x0022u, 0x22D2u, 0x0C9Au, 0xFFFFu, 0xFFFEu, 0x6600u, 0xFFF6u, 0x217Cu,
    0x0002u, 0x0000u, 0x0080u, 0x3028u, 0x0088u, 0x317Cu, 0x8380u, 0x0096u,
    0x4E75u, 0x00E0u, 0x0002u, 0x00E2u, 0x1000u, 0x00E4u, 0x0002u, 0x00E6u,
    0x3000u, 0x00E8u, 0x0002u, 0x00EAu, 0x5000u, 0x00ECu, 0x0002u, 0x00EEu,
    0x7000u, 0x00F0u, 0x0002u, 0x00F2u, 0x9000u, 0x00F4u, 0x0002u, 0x00F6u,
    0xB000u, 0xFFFFu, 0xFFFEu
};

/* Loads a listing at PROGRAM_BASE and boots the machine into it through
 * the reset vectors - R0426's own loader, unchanged in shape. */
static am_status_t load_listing(am_machine_t *m, const uint16_t *words, unsigned count)
{
    unsigned char vector_image[8];
    am_status_t status;
    unsigned i;

    status = compose(m);
    if (status != AM_OK) {
        return status;
    }
    vector_image[0] = (unsigned char)(INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(PROGRAM_BASE & 0xFFu);
    status = am_memory_load_rom(&m->memory, vector_image, 8u);
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_set_overlay(&m->memory, 0);
    if (status != AM_OK) {
        return status;
    }
    for (i = 0u; i < count; i++) {
        put(m, PROGRAM_BASE + 2u * (uint32_t)i, words[i]);
    }
    m->cpu.pc = PROGRAM_BASE;
    m->cpu.ssp -= 4u;
    (void)am_memory_storage_write32(&m->memory, m->cpu.ssp, HALT_ADDR);
    return AM_OK;
}

static unsigned run_listing(am_machine_t *m, unsigned limit)
{
    unsigned steps = 0u;

    while (m->cpu.pc != HALT_ADDR && steps < limit) {
        if (am_machine_step(m) != AM_OK) {
            break;
        }
        steps++;
    }
    return steps;
}

/* Steps the 68000 until the machine has reached a given (vpos) inside a
 * later frame - the hires listing never returns, so its display has to
 * be sampled while it runs. */
static int step_to_frame_line(am_machine_t *m, uint32_t frame, uint16_t vpos, unsigned limit)
{
    unsigned steps = 0u;

    while (steps < limit) {
        if (m->timing.frame > frame
                || (m->timing.frame == frame && m->timing.vpos >= vpos)) {
            return 1;
        }
        if (am_machine_step(m) != AM_OK) {
            return 0;
        }
        steps++;
    }
    return 0;
}

/* The hires listing never returns: its display has to be sampled while
 * the program runs, or its own VLOOP would stop servicing VERTB and the
 * bitplane pointer would never be reloaded. */
static int step_to_completed_line(am_machine_t *m, uint16_t vpos, unsigned limit)
{
    unsigned steps = 0u;

    while (steps < limit) {
        if (m->timing.vpos == (uint16_t)(vpos + 1u)) {
            return 1;
        }
        if (am_machine_step(m) != AM_OK) {
            return 0;
        }
        steps++;
    }
    return 0;
}

static void test_group1_listings(void)
{
    am_display_line_t line;
    unsigned steps;
    unsigned i;
    int ok;
    /* R0431: the hires listing's own LOF arm, read from VPOSR and used
     * by the two oracles below (ADR-0040 D6's claim correction). */
    int listing_lof = 0;
    unsigned lof_base = 80u;

    printf("test_group1_listings\n");

    /* ---------------- node02CC - lores_playfield.asm ---------------- */
    CHECK(load_listing(&g_m, k_lores, 68u) == AM_OK, "lores_playfield.asm loads");
    steps = run_listing(&g_m, 200000u);
    CHECK(steps < 200000u && g_m.cpu.pc == HALT_ADDR,
          "*** node02CC's lores_playfield.asm RUNS TO COMPLETION on the model's own "
          "68000 - every register write below reached Denise through the historically "
          "faithful path, instruction by instruction, and nothing in the program was "
          "authored here");
    CHECK(g_m.chipset.bplcon0 == 0x1200u && den(&g_m)->bplcon1 == 0x0000u
              && g_m.chipset.diwstrt == 0x2C81u && g_m.chipset.diwstop == 0xF4C1u
              && g_m.chipset.ddfstrt == 0x0038u && g_m.chipset.ddfstop == 0x00D0u,
          "...and its control writes landed: BPLCON0 $1200 (one bitplane, composite "
          "colour enabled), BPLCON1 $0000, the NTSC window $2C81/$F4C1, DDF $38/$D0");
    CHECK(den(&g_m)->colour[0] == 0x0F00u && den(&g_m)->colour[1] == 0x0FF0u,
          "...and its two colour writes landed in den_color: COLOR00 = $0F00 (red "
          "background) and COLOR01 = $0FF0 (yellow) - the thirty-four addresses "
          "ADR-0037 D2 claims, reached from a MOVE.W instruction");

    /*
     * THE WINDOW THE LISTING ITSELF WRITES is NTSC's $F4C1, not PAL's
     * $2CC1 (Gate 2 attempt 1's B4 corrected the Gate 1 draft here):
     * VSTOP's V7 is 1, so V8 is forced to 0 and VSTOP is 244 - lines
     * 44-243, which is also exactly the 200 lines the 8,000-byte fill
     * covers at 40 bytes a line. HSTART $81 = lores 129, HSTOP $C1 + 256
     * = 449, so positions 129-448: 320 lores pixels, the manual's own
     * "320 x 200 playfield".
     */
    ok = run_to_completed_line(&g_m, 100u);
    line = line_of(&g_m);
    CHECK(ok && line.vpos == 100u && line.units == 908u,
          "a completed PAL line is 908 hires periods long and carries its OWN vpos - "
          "227 colour clocks x 4 (F-DN6), counted by den_tick and never queried from "
          "the timing (ADR-0037 D3's line boundary)");
    {
        int stripes_ok = 1;
        int border_ok = 1;

        /* The fill is $FF00FF00 - every word $FF00, MSB first: eight
         * pixels of COLOR01 then eight of COLOR00, from the window's
         * first position. */
        for (i = 0u; i < 320u; i++) {
            unsigned u = 2u * (129u + i);
            uint16_t want = ((i % 16u) < 8u) ? 0x0FF0u : 0x0F00u;

            if (line.colour[u] != want || line.colour[u + 1u] != want) {
                stripes_ok = 0;
            }
        }
        for (i = 0u; i < 258u; i++) {
            if (line.colour[i] != 0x0F00u) {
                border_ok = 0;
            }
        }
        for (i = 2u * 449u; i < line.units; i++) {
            if (line.colour[i] != 0x0F00u) {
                border_ok = 0;
            }
        }
        CHECK(stripes_ok,
              "*** node02CC's picture, pixel by pixel: lores positions 129-448 of line "
              "100 alternate EIGHT pixels of COLOR01 $0FF0 and eight of COLOR00 $0F00, "
              "starting with COLOR01 - which is $FF00 serialized MSB first (F-DN5) "
              "through the fetch engine, the delay tap and the colour lookup, and each "
              "lores pixel is TWO IDENTICAL PERIODS (F-DN6)");
        CHECK(border_ok,
              "...and everything outside lores 129-448 is COLOR00 - \"COLOR00 ... is "
              "also displayed outside the defined display window, in the border area\" "
              "(F-DN4, node0067)");
    }
    ok = run_to_completed_line(&g_m, 43u);   /* the next frame's line 43 */
    line = line_of(&g_m);
    {
        int blank = 1;

        for (i = 0u; i < line.units; i++) {
            if (line.colour[i] != 0x0F00u) {
                blank = 0;
            }
        }
        CHECK(ok && line.vpos == 43u && blank,
              "line 43 is entirely COLOR00: VSTART is $2C = 44, and the vertical half "
              "of the window closes the whole line, border and playfield alike "
              "(node006F: \"You cannot display objects outside of the defined display "
              "window\")");
    }
    ok = run_to_completed_line(&g_m, 244u);
    line = line_of(&g_m);
    {
        int blank = 1;

        for (i = 0u; i < line.units; i++) {
            if (line.colour[i] != 0x0F00u) {
                blank = 0;
            }
        }
        CHECK(ok && line.vpos == 244u && blank,
              "and line 244 likewise - VSTOP is $F4 with V7 = 1, so V8 is forced to 0 "
              "and the window's last line is 243 (F-DN8's complement rule, the SAME "
              "helper the fetch engine uses since R0410)");
    }

    /* ---------------- node02CD - hires_playfield.asm ---------------- */
    CHECK(load_listing(&g_m, k_hires, 103u) == AM_OK, "hires_playfield.asm loads");
    steps = 0u;
    while (g_m.chipset.dmacon == 0u && steps < 2000000u) {
        if (am_machine_step(&g_m) != AM_OK) {
            break;
        }
        steps++;
    }
    CHECK(g_m.chipset.dmacon == 0x0300u,
          "*** node02CD's hires_playfield.asm runs its 401-block fill on the model's "
          "own 68000 and reaches its DMACON write - $8300 SET of DMAEN and BPLEN, no "
          "Copper, which is what the listing enables");
    CHECK(g_m.chipset.bplcon0 == 0x9204u && g_m.chipset.bpl1mod == (int16_t)80
              && g_m.chipset.ddfstrt == 0x003Cu && g_m.chipset.ddfstop == 0x00D4u,
          "...with BPLCON0 $9204 (HIRES, one bitplane, and LACE - CONSUMED since "
          "R0431: bit 2 reaches the master clock through the bus's step (0) and the "
          "fields alternate), BPL1MOD 80 and the hires DDF $3C/$D4");
    {
        uint16_t vposr = 0xFFFFu;

        (void)am_chipset_beam_read(&g_m.chipset, &g_m.timing,
                                   AM_CHIPSET_CUSTOM_VPOSR, &vposr);
        listing_lof = ((vposr & 0x8000u) != 0u) ? 1 : 0;
        lof_base = listing_lof ? 0u : 80u;
        CHECK(listing_lof == (g_m.timing.lof != 0u ? 1 : 0),
              "*** and the model's VPOSR reads its LOF bit FROM THE FIELD FLOP (R0431, "
              "ADR-0040 D4 - interpretation I-6 discharged, the literal retired). The "
              "listing set LACE in its first instructions, so the fields alternate and "
              "the bit selects which of its two arms the field under test takes. "
              "R0427's own claim here - LOF = 0 PERMANENTLY, the LOF = 1 arm "
              "unreachable - is corrected by R0431, not merely re-worded");
    }
    CHECK(step_to_frame_line(&g_m, g_m.timing.frame + 2u, 5u, 4000000u),
          "...two more fields run, so the listing's own VLOOP has serviced a VERTB at "
          "a frame wrap and the field under test is a clean one");
    CHECK(g_m.chipset.bpl_pt[0] >= (uint32_t)(0x00020000u + lof_base)
              && g_m.chipset.bpl_pt[0] < (uint32_t)(0x00020000u + lof_base + 0x3B0u),
          "...and the listing reloaded BPL1PT from the arm ITS OWN LOF READ selects: "
          "$20000 on a long field, $20050 - byte 80 of the fill - on a short one "
          "(F-IL8, node02CD's own comment), plus whatever the first few lines have "
          "already fetched. Two fields on is the SAME field parity as the read above, "
          "because the fields alternate one for one");
    {
        int shape_ok = 1;
        unsigned j;

        for (j = 0u; j < 3u; j++) {
            if (!step_to_completed_line(&g_m, (uint16_t)(44u + j), 4000000u)) {
                shape_ok = 0;
                break;
            }
            line = line_of(&g_m);
            if (line.vpos != (uint16_t)(44u + j)) {
                shape_ok = 0;
                break;
            }
            for (i = 0u; i < 640u; i++) {
                /*
                 * ADR-0037 D8.1's FORMULA, from the listing's CODE and
                 * not from its comments (Gate 2 attempt 2's B1): DBRA
                 * decrements THEN tests for -1, so `MOVE.W #20 / DBRA`
                 * writes 21 long words and `MOVE.W #400 / DBRA` runs 401
                 * times - 401 blocks of 84 bytes, block b holding 21
                 * copies of CHARLIST[b mod 8]. With BPL1MOD 80 the
                 * pointer advances 160 bytes per displayed line, and the
                 * field starts at byte 80 on a SHORT field and byte 0 on
                 * a LONG one - `lof_base`, the arm the listing's own
                 * LOF read selected (R0431 claim correction, ADR-0040
                 * D6; R0427 could only ever see the 80).
                 */
                unsigned m = lof_base + 160u * j + 4u * (i / 32u);
                unsigned bit = 31u - (i % 32u);
                uint16_t want = ((k_charlist[(m / 84u) % 8u] >> bit) & 1u)
                                    ? 0x0FFFu : 0x000Fu;

                if (line.colour[258u + i] != want) {
                    shape_ok = 0;
                }
            }
        }
        CHECK(shape_ok,
              "*** node02CD's picture, all 640 HIRES pixels of the first three "
              "displayed lines, against the formula the listing's own DBRA arithmetic "
              "gives: pixel x of displayed line j is white $0FFF iff bit 31 - (x mod "
              "32) of CHARLIST[(base + 160j + 4*(x/32)) / 84 mod 8] is set, else blue "
              "$000F - where base is 0 on a long field and 80 on a short one, the two "
              "arms of the listing's own LOF branch (R0431). In hires ONE period is ONE pixel, so 640 pixels fill 640 periods "
              "of the window's 320 lores positions");
    }
    {
        int border_ok = 1;

        for (i = 0u; i < 258u; i++) {
            if (line.colour[i] != 0x000Fu) {
                border_ok = 0;
            }
        }
        CHECK(border_ok,
              "...and the border is blue: COLOR00 $000F, the listing's own background");
    }

    /* ---------------- node02D1 - HAM_playfield.asm ---------------- */
    CHECK(load_listing(&g_m, k_ham, 123u) == AM_OK, "HAM_playfield.asm loads");
    steps = run_listing(&g_m, 500000u);
    CHECK(steps < 500000u && g_m.cpu.pc == HALT_ADDR,
          "*** node02D1's HAM_playfield.asm RUNS TO COMPLETION on the model's own "
          "68000 - six bitplane fills, thirty-three colour writes and a Copper list");
    {
        int black = 1;

        for (i = 0u; i < 32u; i++) {
            if (den(&g_m)->colour[i] != 0x0000u) {
                black = 0;
            }
        }
        CHECK(black && g_m.chipset.bplcon0 == 0x6A00u,
              "...and ALL THIRTY-TWO colour registers are black with BPLCON0 = $6A00 "
              "(BPU 6, HOMOD, composite colour) - the listing's own way of proving the "
              "colours are generated by hold-and-modify. Its `MOVE.W #32 / DBRA` loop "
              "writes THIRTY-THREE registers, COLOR00-COLOR31 and then $1C0, which is "
              "an unclaimed offset: the placeholder swallows it, exercised for free");
    }
    CHECK(run_to_completed_line(&g_m, 100u), "the HAM display reaches line 100");
    line = line_of(&g_m);
    {
        /*
         * AN INDEPENDENT GENERATOR, written from the Gate 0 record's
         * F-DN11 TEXT and reading the bitplane bytes back out of chip
         * RAM - it never calls den_colour and knows nothing about the
         * implementation:
         *
         *   "If the 6-5 bit combination from planes 6 and 5 for any
         *   given pixel is 00, normal color selection procedure is
         *   followed ... If the 6-5 bit combination is 01, the color of
         *   the pixel immediately to the left of this pixel is
         *   duplicated and then modified. The bit combinations from
         *   planes 4 - 1 are used to replace the four 'blue' bits" -
         *   and likewise 10 for red, 11 for green (Table 3-19).
         *
         * The hold starts at COLOR00 = $000 because the pixels before
         * the window are border (convention C-DN2), and DDF $38/$D0 with
         * BPLxMOD 0 gives 20 words = 40 bytes a line, so displayed line
         * 100 reads bytes (100 - 44) * 40 of each plane.
         */
        const uint32_t base[6] = {
            0x00021000u, 0x00023000u, 0x00025000u,
            0x00027000u, 0x00029000u, 0x0002B000u
        };
        unsigned row = (100u - 44u) * 40u;
        uint16_t hold = 0x0000u;
        unsigned mismatches = 0u;
        unsigned x;

        for (x = 0u; x < 320u; x++) {
            unsigned code = 0u;
            unsigned plane;
            unsigned ctrl;
            unsigned data;
            uint16_t rgb;

            for (plane = 0u; plane < 6u; plane++) {
                uint8_t by = 0u;

                (void)am_memory_read8(&g_m.memory,
                                      base[plane] + row + (x >> 3), &by);
                code |= (unsigned)((by >> (7u - (x & 7u))) & 1u) << plane;
            }
            ctrl = (code >> 4) & 3u;
            data = code & 0x0Fu;
            if (ctrl == 0u) {
                rgb = 0x0000u;                                  /* all registers black */
            } else if (ctrl == 1u) {
                rgb = (uint16_t)((hold & 0x0FF0u) | data);      /* blue  replaced */
            } else if (ctrl == 2u) {
                rgb = (uint16_t)((hold & 0x00FFu) | (data << 8)); /* red  replaced */
            } else {
                rgb = (uint16_t)((hold & 0x0F0Fu) | (data << 4)); /* green replaced */
            }
            hold = rgb;
            if (line.colour[2u * (129u + x)] != rgb
                    || line.colour[2u * (129u + x) + 1u] != rgb) {
                mismatches++;
            }
        }
        CHECK(mismatches == 0u,
              "*** node02D1's picture, all 320 pixels of line 100, against an "
              "INDEPENDENT generator written from F-DN11's text and reading the "
              "bitplane bytes out of chip RAM. Every pixel of a HAM line is a function "
              "of the pixel to its left, so a single wrong hold would break the whole "
              "line from that point on - which is exactly why this oracle is worth "
              "having and why ADR-0037 D5 keeps HAM inside the machine");
        CHECK(line.colour[258u] == 0x0000u && line.colour[260u] == 0x0001u
                  && line.colour[262u] == 0x0201u && line.colour[264u] == 0x0301u
                  && line.colour[266u] == 0x0341u && line.colour[268u] == 0x0351u
                  && line.colour[270u] == 0x0356u && line.colour[272u] == 0x0357u,
              "...and the first EIGHT pixels hand-checked against Table 3-19: $000, "
              "$001, $201, $301, $341, $351, $356, $357 - the hold starting at the "
              "border's COLOR00 = $000 (C-DN2) and each pixel replacing one four-bit "
              "component of the one before it");
    }
}

/* ================================================================== *
 * GROUP 2 - Figure 3-4's four columns (D8.2)
 * ================================================================== */
static void test_group2_figure_3_4(void)
{
    am_display_line_t line;
    uint16_t words[6];

    printf("test_group2_figure_3_4\n");

    /*
     * Figure 3-4 (F-DN9) prints five bitplanes and four pixel columns:
     * planes 5..1 read 1 1 0 0 / 1 0 1 0 / 1 0 0 1 / 0 1 1 1 / 0 0 1 0
     * across the four pixels, and the figure's caption gives COLOR28,
     * COLOR18, COLOR11 and COLOR6. Read down each column:
     *
     *   pixel 0: 1 1 1 0 0 -> 16 + 8 + 4      = 28
     *   pixel 1: 1 0 0 1 0 -> 16 + 2          = 18
     *   pixel 2: 0 1 0 1 1 ->  8 + 2 + 1      = 11
     *   pixel 3: 0 0 1 1 0 ->  4 + 2          =  6
     *
     * "Values in the highest numbered bitplane have the highest
     * significance" - plane 5 is bit 4 of the code, plane 1 is bit 0.
     * The four pixels are the top four bits of each plane's word,
     * because the MSB is output first (F-DN5).
     */
    CHECK(stage(&g_m, BPU(5)), "a machine composes with five bitplanes, lores");
    words[0] = 0x2000u;   /* plane 1: 0 0 1 0 */
    words[1] = 0x7000u;   /* plane 2: 0 1 1 1 */
    words[2] = 0x9000u;   /* plane 3: 1 0 0 1 */
    words[3] = 0xA000u;   /* plane 4: 1 0 1 0 */
    words[4] = 0xC000u;   /* plane 5: 1 1 0 0 */
    words[5] = 0x0000u;   /* plane 6: unused at BPU 5 */
    CHECK(probe_word(&g_m, words, &line), "the six latches load and the line completes");
    CHECK(line.code[pixel_period(0u, 0u, 0)] == 28u
              && line.code[pixel_period(1u, 0u, 0)] == 18u
              && line.code[pixel_period(2u, 0u, 0)] == 11u
              && line.code[pixel_period(3u, 0u, 0)] == 6u,
          "*** Figure 3-4's four columns give planar codes 28, 18, 11, 6 - plane 5 "
          "most significant, plane 1 least, MSB of each word first (F-DN9, F-DN5)");
    {
        /* Give the four registers distinct colours and check the LOOKUP,
         * not only the code: "One of these registers at a time is
         * selected (by the BPLxDAT serialized video code) for
         * presentation at the RGB video output pins" (node0027). */
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 28u), 0x0ABCu);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 18u), 0x0DEFu);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 11u), 0x0123u);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 6u), 0x0456u);
        CHECK(probe_word(&g_m, words, &line), "the same word again, with colours set");
        CHECK(line.colour[pixel_period(0u, 0u, 0)] == 0x0ABCu
                  && line.colour[pixel_period(1u, 0u, 0)] == 0x0DEFu
                  && line.colour[pixel_period(2u, 0u, 0)] == 0x0123u
                  && line.colour[pixel_period(3u, 0u, 0)] == 0x0456u,
              "...and the codes SELECT COLOR28, COLOR18, COLOR11 and COLOR6, which is "
              "Figure 3-4's own caption - the planar code and the colour are both "
              "published, per period (ADR-0037 D5)");
    }
    CHECK(bus_write16(&g_m, REG_COLOR(28), 0xFABCu) == AM_OK
              && den(&g_m)->colour[28] == 0x0ABCu,
          "*** a colour register stores only TWELVE bits: F-DN4's bits 15-12 are "
          "\"Unused (set these to 0)\" and ADR-0037 D1 masks at the write, so an "
          "unmasked $F000 cannot become dead state that splits two behaviourally "
          "identical machines under the determinism memcmp (convention C-DN6)");
}

/* ================================================================== *
 * GROUP 3 - dual playfield (D8.3)
 * ================================================================== */

/* Builds the six plane words so that lores pixel 0 carries the given
 * PF1 and PF2 codes: PF1 is planes 1, 3, 5 with plane 5 most
 * significant, PF2 is planes 2, 4, 6 with plane 6 most significant
 * (F-DN10, node007A). */
static void dual_word(uint16_t words[6], unsigned pf1, unsigned pf2)
{
    words[0] = (uint16_t)(((pf1 >> 0) & 1u) << 15);
    words[2] = (uint16_t)(((pf1 >> 1) & 1u) << 15);
    words[4] = (uint16_t)(((pf1 >> 2) & 1u) << 15);
    words[1] = (uint16_t)(((pf2 >> 0) & 1u) << 15);
    words[3] = (uint16_t)(((pf2 >> 1) & 1u) << 15);
    words[5] = (uint16_t)(((pf2 >> 2) & 1u) << 15);
}

static void test_group3_dual_playfield(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned pf1;
    unsigned pf2;
    unsigned i;
    int ok;

    printf("test_group3_dual_playfield\n");

    /* Thirty-two distinguishable colours, so no assertion can pass by
     * two registers happening to hold the same value. */
    CHECK(stage(&g_m, (uint16_t)(BPU(6) | BPLCON0_DBLPF)),
          "a machine composes with six bitplanes, DBLPF set, lores");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }

    /* ---- PF1 in front (PF2PRI = 0) ---- */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, 0x0000u);
    ok = 1;
    for (pf1 = 0u; pf1 < 8u; pf1++) {
        for (pf2 = 0u; pf2 < 8u; pf2++) {
            uint16_t want;

            dual_word(words, pf1, pf2);
            if (!probe_word(&g_m, words, &line)) {
                ok = 0;
                break;
            }
            if (pf1 != 0u) {
                want = (uint16_t)(0x0100u + pf1);          /* COLOR1-COLOR7 */
            } else if (pf2 != 0u) {
                want = (uint16_t)(0x0100u + 8u + pf2);     /* COLOR9-COLOR15 */
            } else {
                want = 0x0100u;                            /* COLOR00 */
            }
            if (line.colour[pixel_period(0u, 0u, 0)] != want) {
                ok = 0;
            }
            if (line.code[pixel_period(0u, 0u, 0)]
                    != (uint8_t)((((pf1 >> 0) & 1u) << 0) | (((pf2 >> 0) & 1u) << 1)
                                 | (((pf1 >> 1) & 1u) << 2) | (((pf2 >> 1) & 1u) << 3)
                                 | (((pf1 >> 2) & 1u) << 4) | (((pf2 >> 2) & 1u) << 5))) {
                ok = 0;
            }
        }
    }
    CHECK(ok,
          "*** all SIXTY-FOUR (PF1, PF2) code pairs with PF2PRI = 0: PF1's 001-111 "
          "select COLOR1-COLOR7 (Table 3-10) and win; where PF1 is 000 - \"Transparent "
          "mode\" - PF2's 001-111 show through as COLOR9-COLOR15 (Table 3-11: \"Selects "
          "'transparent' mode instead of selecting color register 8\"); where BOTH are "
          "000 the background COLOR00 shows (Figure 3-12's own legend). And in every "
          "one of the 64 the PLANAR CODE published beside the colour is the six raw "
          "plane bits, not the playfield codes (F-DN15) - which is what R0429's "
          "collisions will read");

    /* ---- PF2 in front (PF2PRI = 1) ---- */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_PF2PRI);
    ok = 1;
    for (pf1 = 0u; pf1 < 8u; pf1++) {
        for (pf2 = 0u; pf2 < 8u; pf2++) {
            uint16_t want;

            dual_word(words, pf1, pf2);
            if (!probe_word(&g_m, words, &line)) {
                ok = 0;
                break;
            }
            if (pf2 != 0u) {
                want = (uint16_t)(0x0100u + 8u + pf2);
            } else if (pf1 != 0u) {
                want = (uint16_t)(0x0100u + pf1);
            } else {
                want = 0x0100u;
            }
            if (line.colour[pixel_period(0u, 0u, 0)] != want) {
                ok = 0;
            }
        }
    }
    CHECK(ok,
          "*** and all sixty-four again with PF2PRI = 1 (BPLCON2 bit 6): \"Playfield 2 "
          "(even planes) has priority over (appears in front of) playfield 1 (odd "
          "planes)\" - the ONLY thing that changes is which playfield's transparency "
          "lets the other through");

    /* ---- independent delays (node007B: "They can be scrolled separately") ---- */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON2, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0031u);   /* PF2H = 3, PF1H = 1 */
    dual_word(words, 1u, 1u);
    CHECK(probe_word(&g_m, words, &line), "one pixel in each playfield, delays 1 and 3");
    CHECK(line.colour[pixel_period(0u, 1u, 0)] == 0x0101u
              && line.colour[pixel_period(0u, 3u, 0)] == 0x0109u
              && line.colour[pixel_period(0u, 0u, 0)] == 0x0100u,
          "*** PF1H delays the ODD planes and PF2H the EVEN ones, INDEPENDENTLY "
          "(node007B: \"They can be scrolled separately\"; F-DN3): with PF1H = 1 the "
          "odd-plane pixel lands one lores pixel right of undelayed, with PF2H = 3 the "
          "even-plane pixel three, and the undelayed position shows the background");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0000u);

    /* ---- hires dual playfield: two planes each, and no rule of its own ---- */
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(4) | BPLCON0_DBLPF)),
          "a machine composes with four bitplanes, DBLPF, HIRES");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }
    ok = 1;
    for (pf1 = 0u; pf1 < 4u; pf1++) {
        for (pf2 = 0u; pf2 < 4u; pf2++) {
            uint16_t want;

            dual_word(words, pf1, pf2);
            words[4] = 0x0000u;
            words[5] = 0x0000u;
            if (!probe_word(&g_m, words, &line)) {
                ok = 0;
                break;
            }
            want = (pf1 != 0u) ? (uint16_t)(0x0100u + pf1)
                 : (pf2 != 0u) ? (uint16_t)(0x0100u + 8u + pf2)
                 : 0x0100u;
            if (line.colour[pixel_period(0u, 0u, 1)] != want) {
                ok = 0;
            }
        }
    }
    CHECK(ok,
          "*** Table 3-12's hires dual playfield - two planes each, PF1 codes 01-11 to "
          "COLOR1-3 and PF2's to COLOR9-11 - comes out of the SAME rule with no hires "
          "case of its own (ADR-0037 D4, Gate 2 attempt 1's C1): Denise serializes all "
          "six latches in both resolutions, and the two-plane limit is the FETCH "
          "pattern's, which has no cells for planes 5 and 6 in hires (F-BP12)");
}

/* ================================================================== *
 * GROUP 4 - hold-and-modify (D8.4)
 * ================================================================== */

/* Builds the six plane words so that lores pixel 0 carries `code`. */
static void code_word(uint16_t words[6], unsigned code)
{
    unsigned i;

    for (i = 0u; i < 6u; i++) {
        words[i] = (uint16_t)(((code >> i) & 1u) << 15);
    }
}

static void test_group4_ham(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned i;

    printf("test_group4_ham\n");

    CHECK(stage(&g_m, (uint16_t)(BPU(6) | BPLCON0_HOMOD)),
          "a machine composes with six bitplanes and HOMOD, lores - node008F's four "
          "conditions: HOMOD = 1, DBLPF = 0, HIRES = 0, BPU 101 or 110");
    for (i = 0u; i < 16u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0700u + 0x0010u * i));
    }

    /* Table 3-19's control code 00: normal selection from planes 4-1. */
    code_word(words, 0x05u);                    /* ctrl 00, data 0101 = 5 */
    CHECK(probe_word(&g_m, words, &line), "a HAM pixel with control code 00");
    CHECK(line.colour[pixel_period(0u, 0u, 0)] == (uint16_t)(0x0700u + 0x0050u),
          "*** HAM control code 00: \"normal color selection procedure is followed. "
          "Thus, the bit combinations from planes 4 - 1, in that order of "
          "significance, are used to choose one of 16 color registers (registers 0 - "
          "15)\" (F-DN11) - COLOR5 here, and NOT COLOR at the six-bit code");

    /*
     * The three MODIFY codes, in one word so the hold really is "the
     * pixel immediately to the left": pixel 0 selects COLOR5 = $0750,
     * pixel 1 replaces its blue with $C, pixel 2 its red with $3, pixel
     * 3 its green with $9 (Table 3-19: 01 blue, 10 red, 11 green).
     */
    words[0] = 0x0000u;
    words[1] = 0x0000u;
    words[2] = 0x0000u;
    words[3] = 0x0000u;
    words[4] = 0x0000u;
    words[5] = 0x0000u;
    /* pixel 0: code 00 0101 ; pixel 1: 01 1100 ; pixel 2: 10 0011 ;
     * pixel 3: 11 1001 - bit b of plane p, MSB first. */
    {
        static const unsigned k_codes[4] = { 0x05u, 0x1Cu, 0x23u, 0x39u };
        unsigned k;

        for (k = 0u; k < 4u; k++) {
            for (i = 0u; i < 6u; i++) {
                words[i] = (uint16_t)(words[i]
                                      | (uint16_t)(((k_codes[k] >> i) & 1u) << (15u - k)));
            }
        }
    }
    CHECK(probe_word(&g_m, words, &line), "four HAM pixels, one per control code");
    CHECK(line.colour[pixel_period(0u, 0u, 0)] == 0x0750u
              && line.colour[pixel_period(1u, 0u, 0)] == 0x075Cu
              && line.colour[pixel_period(2u, 0u, 0)] == 0x035Cu
              && line.colour[pixel_period(3u, 0u, 0)] == 0x039Cu,
          "*** Table 3-19's four control codes in sequence: 00 selects COLOR5 $0750; "
          "01 holds red and green and replaces BLUE with the planes 4-1 bits ($075C); "
          "10 replaces RED ($035C); 11 replaces GREEN ($039C). Each pixel modifies the "
          "one IMMEDIATELY TO ITS LEFT - the emitted colour, not a register");

    /* BPU = 5: plane 6's data is present in the latch and IGNORED. */
    CHECK(stage(&g_m, (uint16_t)(BPU(5) | BPLCON0_HOMOD)),
          "a machine composes with FIVE bitplanes and HOMOD");
    for (i = 0u; i < 16u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0700u + 0x0010u * i));
    }
    code_word(words, 0x25u);            /* plane 6 set: would be ctrl 10 at BPU 6 */
    CHECK(probe_word(&g_m, words, &line), "a pixel with plane 6 data at BPU 5");
    CHECK(line.colour[pixel_period(0u, 0u, 0)] == (uint16_t)(0x0700u + 0x0050u)
              && line.code[pixel_period(0u, 0u, 0)] == 0x05u,
          "*** with BPU = 5 the sixth plane's LATCH still holds data and Denise "
          "ignores it: \"If only five bitplanes are used, the data from the sixth "
          "plane is automatically supplied with the value as 0\" (F-DN11). The control "
          "code is therefore 00 and not 10, and the published planar code drops the "
          "bit too - BPU masking happens at the tap, before both (ADR-0037 D3 step 3)");

    /* HOMOD with HIRES: normal selection, convention C-DN3. */
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(6) | BPLCON0_HOMOD)),
          "a machine composes with HOMOD and HIRES together");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }
    code_word(words, 0x25u);
    CHECK(probe_word(&g_m, words, &line), "a pixel with HOMOD and HIRES");
    CHECK(line.colour[pixel_period(0u, 0u, 1)] == (uint16_t)(0x0100u + 5u),
          "*** HOMOD with HIRES = 1 is HAM INACTIVE and normal selection applies, and "
          "that is CONVENTION C-DN3 over a corpus silence, not a sourced rule: "
          "node008F lists HIRES = 0 among HAM's four conditions and says nothing about "
          "what happens when it is set. The fall-through drops plane 6's bit ($25 & 31 "
          "= 5), which is the same convention's other half - Table 3-17 is a FIVE-bit "
          "table. Trigger: a hardware result for HOMOD with HIRES");

    /* The hold across the border, and across the line boundary. */
    CHECK(stage(&g_m, (uint16_t)(BPU(6) | BPLCON0_HOMOD)),
          "a machine composes for the hold-across-the-border check");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0FFFu);
    code_word(words, 0x10u);            /* ctrl 01, data 0000: blue := 0 */
    CHECK(probe_word(&g_m, words, &line), "a modifying pixel whose left neighbour is border");
    CHECK(line.colour[pixel_period(0u, 0u, 0)] == 0x0FF0u,
          "*** the first modified pixel modifies the BORDER's colour: den_hold is the "
          "previous EMITTED colour whatever it was, and with the window's left edge "
          "before it that is COLOR00 = $0FFF here, so a blue-replace with data 0 gives "
          "$0FF0. Convention C-DN2, chosen because it needs no reset rule and gives "
          "COLOR00 anyway wherever the border precedes the window - which is every "
          "standard display. Trigger: a hardware pixel dump of such a line");
}

/* ================================================================== *
 * GROUP 5 - extra half-brite (D8.5)
 * ================================================================== */
static void test_group5_ehb(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned code;
    unsigned i;
    int ok;

    printf("test_group5_ehb\n");

    /*
     * node0098: "To use EHB mode, you must set up six bitplanes. Then
     * set BPU=6 ... Set HOMOD=0 (bit 11) and DBLPF=0 (bit 10). In this
     * mode, the information in bitplane 6 controls an intensity
     * reduction in the other 5 bitplanes ... This allows 64 colors to
     * be displayed at one time instead of the usual 32."
     */
    CHECK(stage(&g_m, BPU(6)), "a machine composes with six bitplanes, HOMOD = 0, "
                               "DBLPF = 0 - node0098's own three conditions");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0248u + 0x0111u * (i & 7u) + 0x0100u * (i >> 3)));
    }
    ok = 1;
    for (code = 0u; code < 64u; code++) {
        uint16_t base;
        uint16_t want;

        code_word(words, code);
        if (!probe_word(&g_m, words, &line)) {
            ok = 0;
            break;
        }
        base = den(&g_m)->colour[code & 31u];
        want = (code & 32u) ? (uint16_t)((base >> 1) & 0x0777u) : base;
        if (line.colour[pixel_period(0u, 0u, 0)] != want) {
            ok = 0;
        }
        if (line.code[pixel_period(0u, 0u, 0)] != (uint8_t)code) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** all SIXTY-FOUR EHB codes from thirty-two registers: the first five "
          "planes select the register and the sixth halves it. \"The color register "
          "output selected by the first five bitplanes is shifted to half-intensity by "
          "the sixth bitplane\" - and the arithmetic of \"shifted\" is CONVENTION "
          "C-DN4, one right shift per 4-bit component, because node0098 does not print "
          "it. Trigger: a hardware measurement of an EHB colour. The published planar "
          "code stays the full six bits in both halves (F-DN15)");
    {
        uint16_t base = den(&g_m)->colour[5];

        code_word(words, 0x25u);
        CHECK(probe_word(&g_m, words, &line), "one EHB pixel with plane 6 set");
        CHECK(line.colour[pixel_period(0u, 0u, 0)] == (uint16_t)((base >> 1) & 0x0777u)
                  && ((base >> 1) & 0x0888u) != 0u,
              "...and the $0777 mask is load-bearing, not tidiness: this very colour "
              "HAS bits in $0888 after the shift, so without the mask each component's "
              "shifted-out bit would land in the top of the component below and red "
              "would leak into green, green into blue");
    }

    /* BPU = 6 with HOMOD = 1 is HAM, not EHB. */
    CHECK(stage(&g_m, (uint16_t)(BPU(6) | BPLCON0_HOMOD)),
          "a machine composes with BPU = 6 AND HOMOD = 1");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }
    code_word(words, 0x25u);            /* ctrl 10: replace red with 0101 */
    CHECK(probe_word(&g_m, words, &line), "the same code with HOMOD set");
    CHECK(line.colour[pixel_period(0u, 0u, 0)] == 0x0500u,
          "*** BPU = 6 with HOMOD = 1 is HAM and NOT EHB - node0022's own bit 11 text "
          "makes EHB the HOMAD = 0 case (\"0 = Extra Half Brite (EHB) if HAM=0 and "
          "BPU=6 and DBLPF=0\"), and ADR-0037 D4 tries the four rules in the order "
          "dual, HAM, EHB, single for exactly this reason. Here the previous emitted "
          "colour is the border's $0000 and control code 10 replaces its red with "
          "0101, giving $0500");
}

/* ================================================================== *
 * GROUP 6 - BPLCON1 scroll, Figure 3-24 (D8.6)
 * ================================================================== */

/*
 * Lays out one bitplane and starts bitplane DMA on it.
 *
 * `words_per_line` is how many words the DDF window fetches, and the
 * modulo is set to MINUS twice that so the pointer returns to the start
 * of the buffer at every line's end: every displayed line then shows
 * the SAME words, which is what makes a one-line assertion an assertion
 * about the whole display. F-BP10's modulo is a signed difference and
 * $FFxx is negative - the property test_bitplane_dma.c already pins.
 */
static void bpl_dma(am_machine_t *m, uint16_t ddfstrt, uint16_t ddfstop,
                    uint16_t bplcon0, unsigned words_per_line)
{
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTH, (uint16_t)((PLANE_BASE >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTL, (uint16_t)(PLANE_BASE & 0xFFFEu));
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1MOD,
               (uint16_t)(0x10000u - 2u * words_per_line));
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, ddfstrt);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, ddfstop);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
}

static void test_group6_scroll(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned i;
    int ok;

    printf("test_group6_scroll\n");

    /*
     * FIGURE 3-24 (node02D0, opened at Gate 0): twenty-one words are
     * fetched for a twenty-word display window, and "an extra word of
     * data is fetched but not immediately displayed. The extra word is
     * placed just to the left of the window's leftmost edge ... As the
     * display shifts to the right, the bits in this extra word appear
     * on-screen at the left-hand side of the window" (node0088).
     *
     * DDFSTRT $30 with DDFSTOP $D0 is 21 lores units; the standard
     * window $2C81/$2CC1 is lores 129-448. The plane holds $FFFF in its
     * FIRST word and $0000 in every other, so the early word is the only
     * thing that can appear at all.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, (i == 0u) ? 0xFFFFu : 0x0000u);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0030u, 0x00D0u, BPU(1), 21u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0000u);
    CHECK(run_to_completed_line(&g_m, 100u) && line_of(&g_m).vpos == 100u,
          "the scroll display reaches line 100 with delay 0");
    line = line_of(&g_m);
    ok = 1;
    for (i = 258u; i < line.units; i++) {
        if (line.colour[i] != 0x0000u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** with DDFSTRT $30 and delay 0, the EARLY WORD is not in the window at "
          "all: its sixteen pixels sit at lores 113-128 - one unit (8 colour clocks = "
          "16 lores pixels) left of the standard HSTART 129 - so the window shows "
          "words 2 to 21 and nothing else (Figure 3-24's top half)");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x000Fu);   /* PF1H = 15 */
    CHECK(run_to_completed_line(&g_m, 102u), "one more line with delay 15");
    line = line_of(&g_m);
    ok = 1;
    for (i = 0u; i < 15u; i++) {
        if (line.colour[2u * (129u + i)] != 0x0FFFu
                || line.colour[2u * (129u + i) + 1u] != 0x0FFFu) {
            ok = 0;
        }
    }
    for (i = 15u; i < 320u; i++) {
        if (line.colour[2u * (129u + i)] != 0x0000u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** with delay 15 the SAME fetch shows the early word's LAST FIFTEEN pixels "
          "at the window's left edge - positions 129-143 - and nothing else: \"For "
          "each pixel of delay, the on-screen data shifts one pixel to the right\" "
          "(node0088), so the word that sat at 113-128 now sits at 128-143 and the "
          "window's first fifteen positions are its pixels 1-15. Figure 3-24's bottom "
          "half, exactly");

    /* Hires: the delay unit is a PAIR of hires pixels (C-DN9). */
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(1))),
          "a machine composes in hires for the delay-unit check");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    code_word(words, 0x01u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0000u);
    CHECK(probe_word(&g_m, words, &line), "one hires pixel with delay 0");
    CHECK(line.colour[pixel_period(0u, 0u, 1)] == 0x0FFFu
              && line.colour[pixel_period(0u, 0u, 1) - 1u] == 0x0000u,
          "a hires pixel is ONE period, at 4*(hpos+1) + 6 after the load");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0001u);
    CHECK(probe_word(&g_m, words, &line), "the same pixel with delay 1");
    CHECK(line.colour[pixel_period(0u, 1u, 1)] == 0x0FFFu
              && line.colour[pixel_period(0u, 1u, 1) - 1u] == 0x0000u
              && pixel_period(0u, 1u, 1) == pixel_period(0u, 0u, 1) + 2u,
          "*** one BPLCON1 delay step moves a HIRES pixel by TWO periods, not one - "
          "\"In high resolution mode, scrolling is in increments of 2 pixels\" "
          "(node0088), i.e. the delay unit is one LORES pixel in both modes "
          "(convention C-DN9), which is why the tap is 6 + 2*d and not 6 + d");

    /* Mid-line BPLCON1 change by Copper MOVE (C-DN1). */
    CHECK(compose(&g_m) == AM_OK, "a machine composes for the mid-line scroll change");
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xAAAAu);
    }
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000. HSTART 0 never matches Denise's counter (2..455),
     * so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it WIDE OPEN: on every line the gate's clear and the HSTART match
     * fall on the same position, the clear first, so every period from the first match on is in window (HSTOP 511 never matches). */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0038u, 0x00D0u, BPU(1), 20u);
    /* A Copper list that WAITs for line 100 and then MOVEs BPLCON1. */
    put(&g_m, COPPER_LIST + 0u, (uint16_t)((100u << 8) | 0x0051u));   /* WAIT 100,$50 */
    put(&g_m, COPPER_LIST + 2u, 0xFFFEu);
    put(&g_m, COPPER_LIST + 4u, OFF_BPLCON1);
    put(&g_m, COPPER_LIST + 6u, 0x0001u);
    put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN));
    {
        uint16_t at = 0xFFFFu;
        unsigned guard = 0u;

        while (den(&g_m)->bplcon1 == 0x0000u && guard < 2u * FRAME_LINES * LINE_CCK) {
            (void)elapse(&g_m, 1u);
            at = g_m.timing.hpos;
            guard++;
        }
        CHECK(den(&g_m)->bplcon1 == 0x0001u && g_m.timing.vpos == 100u,
              "the Copper's MOVE to BPLCON1 lands on line 100, at a colour clock the "
              "test observes rather than predicts");
        CHECK(finish_line(&g_m), "and the line completes");
        line = line_of(&g_m);
        /*
         * The plane is solid $AAAA, so the picture is a one-lores-pixel
         * chequer and its PHASE is what a delay change moves. Comparing
         * periods four apart - two lores pixels, one full period of the
         * chequer - reads the phase directly: it is the same on either
         * side of any period where nothing happened, and it INVERTS
         * across the one where the delay changed.
         */
        /*
         * R0551 / ADR-0037 Amendment A1 (RATIFIED 2026-11-02; his Q4 (a): rewritten where it lives). C-DN1's BPLCON1 clause now
         * reads: the write moves the LOAD COMPARISON from 4w on, and the picture changes at the next load of the affected parity,
         * not at the write (D1-A1, D2-A1). The old assertion ("inverts at 4w") is superseded and kept here as the record:
         *
         *     line.colour[4u * at - 4u] == line.colour[4u * at - 8u]
         *     && line.colour[4u * at] != line.colour[4u * at - 4u]
         *     && line.colour[4u * at + 4u] == line.colour[4u * at]
         *
         * The re-derivation, from the specification (R3's T-INC-WINDOW / T-INC-AFTER): with DDFSTRT $38 the lores units start at
         * 56 + 8k and plane 1 lands at the unit's last cell, colour clock 63 + 8k (ADR-0037 D3, F-BP12), so with d = 0 each word
         * loads at 4 * w_L + 6. The first such load at or after 4w is L; from L on the delay is 1, so that word loads two periods
         * later: periods L and L + 1 show COLOR00 (the serializer ran dry: an increase shows zeros, never a pixel twice) and the
         * chequer resumes at L + 2 one lores pixel later - its phase inverted from L on, stable everywhere else.
         */
        {
            unsigned L = 0u, wl;
            int stable_at_write, gap, resumes;

            for (wl = 63u; wl < LINE_CCK; wl += 8u) {
                if (4u * wl + 6u >= 4u * at) {
                    L = 4u * wl + 6u;
                    break;
                }
            }
            stable_at_write = line.colour[4u * at - 4u] == line.colour[4u * at - 8u]
                              && line.colour[4u * at] == line.colour[4u * at - 4u];
            gap = L != 0u && line.colour[L - 2u] == 0x0000u && line.colour[L] == 0x0000u && line.colour[L + 1u] == 0x0000u;
            resumes = L != 0u && line.colour[L + 2u] == 0x0FFFu && line.colour[L + 3u] == 0x0FFFu
                      && line.colour[L + 4u] == 0x0000u && line.colour[L + 6u] == 0x0FFFu;
            CHECK(line.vpos == 100u && stable_at_write && gap && resumes,
                  "*** a Copper MOVE to BPLCON1 at colour clock w (delay 0 -> 1) does NOT change the picture at 4w: "
                  "the chequer's phase is stable across the write, and the change appears at the next plane-1 load L "
                  "(4 * w_L + 6, the first at or after 4w) - two periods of COLOR00 at L, then the chequer one lores "
                  "pixel later from L + 2. C-DN1's BPLCON1 clause as rewritten by ADR-0037 A1 (R0551): the write moves "
                  "the load comparison, never a pixel already shown");
        }
    }
}

/* ================================================================== *
 * GROUP 7 - the display window and the border (D8.7)
 * ================================================================== */
static void test_group7_window(void)
{
    am_display_line_t line;
    unsigned i;
    int ok;

    printf("test_group7_window\n");

    /*
     * THE STANDARD PAL WINDOW: DIWSTRT $2C81, DIWSTOP $2CC1 (Table
     * 3-9's own "normal" pair). HSTART = $81 = 129 with H8 = 0; HSTOP =
     * $C1 + 256 = 449, because "the HSTOP value you write is the actual
     * value minus 256"; VSTART = $2C = 44; VSTOP's V7 is 0, so V8 is
     * forced to its complement 1 and VSTOP is 300 (F-DN8, node0071).
     * 320 lores positions by 256 lines: the manual's own 320 x 256 PAL
     * playfield.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0111u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0038u, 0x00D0u, BPU(1), 20u);
    CHECK(run_to_completed_line(&g_m, 150u), "the display reaches line 150");
    line = line_of(&g_m);
    ok = 1;
    for (i = 0u; i < line.units; i++) {
        unsigned p = i / 2u;
        uint16_t want = (p >= 129u && p < 449u) ? 0x0FFFu : 0x0111u;

        if (line.colour[i] != want) {
            ok = 0;
        }
        if (line.code[i] != ((p >= 129u && p < 449u) ? 1u : 0u)) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** the standard PAL window covers EXACTLY lores positions 129-448 of the "
          "line, and every position outside it is COLOR00 with planar code 0 - the "
          "border. HSTART is the register value ITSELF because the window's unit IS "
          "the lores pixel (node006F: \"the horizontal resolution ... is one low "
          "resolution pixel\"), and HSTOP carries the +256 its own H8 = 1 encodes");
    {
        int first = -1;
        int last = -1;

        for (i = 0u; i < FRAME_LINES; i++) {
            if (!run_to_completed_line(&g_m, (uint16_t)i)) {
                break;
            }
            line = line_of(&g_m);
            if (line.colour[300u] == 0x0FFFu) {
                if (first < 0) {
                    first = (int)i;
                }
                last = (int)i;
            }
        }
        CHECK(first == 44 && last == 299,
              "*** and vertically it covers EXACTLY lines 44-299: VSTART $2C = 44 and "
              "VSTOP $2C with V8 forced to /V7 = 1, i.e. 300. That is 256 lines, the "
              "PAL standard's own count - and it is computed by ONE helper, "
              "bpl_vertical_open, which the fetch engine has used since R0410 "
              "(ADR-0037 D8 forbids a second spelling; the structural check asserts "
              "there is only one)");
    }

    /*
     * An ODD HSTART opens at the SECOND period pair of a colour clock.
     * The discriminator has to be real DATA and not the background,
     * because COLOR00 is what BOTH the border and an empty playfield
     * select - so DDFSTRT is pulled back to its $18 hardware minimum
     * (F-BP9's clamp) and the plane is solid $FFFF, putting playfield
     * pixels either side of position 81.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes for the odd-HSTART check");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0051u);   /* HSTART = $51 = 81, odd */
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2, RE-2.3 (b), RE-2.6; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTOP $00FF (HSTOP 511).
     * Under A3 HSTOP 511 never matches, the window is held across the wrap and the line's first DMA load (fetch from DDF $18) opens the
     * gate LEFT of HSTART - the left edge is then the load, not HSTART. HSTOP $C1 = 449 closes the window on its line, so the line's
     * flip-flop is set by its own HSTART match and the edge is HSTART's, as this check means it. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00C1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0111u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0018u, 0x00D0u, BPU(1), 24u);
    CHECK(run_to_completed_line(&g_m, 100u), "a display whose fetch starts at DDF $18");
    line = line_of(&g_m);
    CHECK(line.colour[2u * 80u] == 0x0111u && line.colour[2u * 80u + 1u] == 0x0111u
              && line.colour[2u * 81u] == 0x0FFFu && line.colour[2u * 81u + 1u] == 0x0FFFu,
          "*** an ODD HSTART opens the window at the SECOND period pair of a colour "
          "clock: lores position p occupies periods 2p and 2p+1 (D3 step 4's p = "
          "2*hpos + (q >= 2)), so p = 81 is the second half of colour clock 40. The "
          "border's COLOR00 $0111 ends and the playfield's COLOR01 begins BETWEEN TWO "
          "PERIODS OF ONE COLOUR CLOCK - which a model that compared the window at "
          "colour-clock resolution could not do");
}

/* ================================================================== *
 * GROUP 8 - fetch-to-display timing, F-DN7 (D8.8)
 * ================================================================== */
static void test_group8_timing(void)
{
    am_display_line_t line;
    unsigned i;

    printf("test_group8_timing\n");

    /*
     * node0072: "there is a difference between the value of window start
     * and data-fetch start of 4.5 color clocks. The normal low
     * resolution DDFSTRT is ($0038). The normal high resolution DDFSTRT
     * is ($003C)" - with the page's own two fractions, $81/2 - 8.5 = $38
     * and $81/2 - 4.5 = $3C. So with the standard DIWSTRT $81 the first
     * fetched word's first pixel must land EXACTLY on lores position
     * 129, in BOTH resolutions. (The prose says 4.5 where its own
     * arithmetic gives both 8.5 and 4.5; recorded as a Family-B outlier
     * in the Gate 0 record, and the arithmetic governs.)
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C40u);   /* HSTART 64: see past it */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0038u, 0x00D0u, BPU(1), 20u);
    CHECK(run_to_completed_line(&g_m, 150u), "a lores display with DDFSTRT $38");
    line = line_of(&g_m);
    CHECK(line.colour[2u * 128u + 1u] == 0x0000u && line.colour[2u * 129u] == 0x0FFFu,
          "*** LORES DDFSTRT $38: the first displayed pixel is at lores position 129 "
          "and position 128 is still background. The unit starts at colour clock $38, "
          "its plane-1 cell is the unit's LAST (F-BP12, so $3F), and D3's tap adds SIX "
          "HIRES PERIODS - 1.5 colour clocks - giving period 4*$3F + 6 = 258 = 2 * 129. "
          "node0072's 8.5 colour clocks, reproduced by a MECHANISM rather than by an "
          "offset in an index (convention C-DN10)");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x003Cu, 0x00D4u, (uint16_t)(BPLCON0_HIRES | BPU(1)), 40u);
    CHECK(run_to_completed_line(&g_m, 150u), "a hires display with DDFSTRT $3C");
    line = line_of(&g_m);
    CHECK(line.colour[257u] == 0x0000u && line.colour[258u] == 0x0FFFu,
          "*** HIRES DDFSTRT $3C: the first displayed pixel is at the SAME lores "
          "position 129, period 258 - the hires unit's plane-1 cell is at $3C + 3 = "
          "$3F and the tap adds the same six periods. ONE latency, both modes, which "
          "is what F-DN7's two standard pairs pin and what makes the tap a constant");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    bpl_dma(&g_m, 0x0030u, 0x00D0u, BPU(1), 21u);
    CHECK(run_to_completed_line(&g_m, 150u), "a lores display with DDFSTRT $30");
    line = line_of(&g_m);
    CHECK(line.colour[2u * 112u + 1u] == 0x0000u && line.colour[2u * 113u] == 0x0FFFu,
          "*** moving DDFSTRT one unit earlier - 8 colour clocks in lores - moves the "
          "first displayed word SIXTEEN LORES PIXELS left, to position 113, with the "
          "window untouched. One fetch unit is one word is sixteen pixels (F-BP2)");

    /*
     * C-DN1's ASYMMETRY between the two writer paths. A Copper MOVE
     * lands INSIDE cop_tick, which ADR-0037 D6 places before den_tick in
     * the same colour clock, so its word is serialized from that colour
     * clock's first period. A CPU access is granted at a colour clock
     * whose chipset tick has ALREADY run (the timed bus path; the same
     * asymmetry ADR-0036 C-BL18 records for BLTSIZE), so its word is
     * serialized from the NEXT colour clock - one colour clock, four
     * periods, later. The CPU half is driven here by writing AFTER the
     * colour clock's tick, which is where the timed bus puts it.
     */
    CHECK(stage(&g_m, BPU(1)), "a machine composes for the two writer paths");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    {
        uint16_t words[6];
        unsigned copper_first;
        unsigned cpu_first;

        /* --- the CPU-like path: a write made after the tick of hpos 40 --- */
        code_word(words, 0x01u);
        CHECK(probe_word(&g_m, words, &line), "a post-tick write at colour clock 40");
        cpu_first = 0u;
        for (i = 0u; i < line.units; i++) {
            if (line.colour[i] == 0x0FFFu) {
                cpu_first = i;
                break;
            }
        }
        CHECK(cpu_first == LOAD_FIRST_PERIOD,
              "a write that lands after colour clock w's tick is serialized from w + "
              "1, so its first pixel is at 4*(w + 1) + 6");

        /* --- the Copper path: a MOVE to BPL1DAT, executed inside cop_tick --- */
        CHECK(compose(&g_m) == AM_OK, "a machine composes for the Copper path");
        /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000. HSTART 0 never matches Denise's counter (2..455),
         * so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it WIDE OPEN: on every line the gate's clear and the HSTART match
         * fall on the same position, the clear first, so every period from the first match on is in window (HSTOP 511 never matches). */
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(1));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
        put(&g_m, COPPER_LIST + 0u, (uint16_t)((100u << 8) | 0x0021u));  /* WAIT 100,$20 */
        put(&g_m, COPPER_LIST + 2u, 0xFFFEu);
        put(&g_m, COPPER_LIST + 4u, OFF_BPL1DAT);
        put(&g_m, COPPER_LIST + 6u, 0x8000u);
        put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
        put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
        (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
        {
            unsigned guard = 0u;
            uint16_t at = 0u;

            while (g_m.chipset.bpl_dat[0] == 0u
                       && guard < 2u * FRAME_LINES * LINE_CCK) {
                (void)elapse(&g_m, 1u);
                at = g_m.timing.hpos;
                guard++;
            }
            CHECK(g_m.chipset.bpl_dat[0] == 0x8000u && g_m.timing.vpos == 100u,
                  "the Copper's MOVE to BPL1DAT lands on line 100");
            CHECK(finish_line(&g_m), "and the line completes");
            line = line_of(&g_m);
            copper_first = 0u;
            for (i = 0u; i < line.units; i++) {
                if (line.colour[i] == 0x0FFFu) {
                    copper_first = i;
                    break;
                }
            }
            CHECK(copper_first == 4u * (unsigned)at + 6u,
                  "*** a COPPER MOVE to BPL1DAT at colour clock w is serialized from "
                  "w's OWN first period, so its first pixel is at 4w + 6 - four "
                  "periods EARLIER than the same write made after the tick. Convention "
                  "C-DN1, and it holds by construction: cop_execute dispatches the "
                  "MOVE through the custom write path inside cop_tick, which ADR-0037 "
                  "D6 places before den_tick");
        }
    }
}

/* ================================================================== *
 * GROUP 9 - a mid-line COLOR change (D8.9)
 * ================================================================== */
static void test_group9_midline_colour(void)
{
    am_display_line_t line;
    unsigned i;
    uint16_t at = 0u;
    unsigned guard = 0u;

    printf("test_group9_midline_colour\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (i = 0u; i < 64u; i++) {
        put(&g_m, PLANE_BASE + 2u * i, 0xFFFFu);
    }
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000. HSTART 0 never matches Denise's counter (2..455),
     * so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it WIDE OPEN: on every line the gate's clear and the HSTART match
     * fall on the same position, the clear first, so every period from the first match on is in window (HSTOP 511 never matches). */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0F00u);
    bpl_dma(&g_m, 0x0038u, 0x00D0u, BPU(1), 20u);
    put(&g_m, COPPER_LIST + 0u, (uint16_t)((100u << 8) | 0x0051u));   /* WAIT 100,$50 */
    put(&g_m, COPPER_LIST + 2u, 0xFFFEu);
    put(&g_m, COPPER_LIST + 4u, OFF_COLOR01);
    put(&g_m, COPPER_LIST + 6u, 0x00F0u);
    put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN));
    while (den(&g_m)->colour[1] == 0x0F00u && guard < 2u * FRAME_LINES * LINE_CCK) {
        (void)elapse(&g_m, 1u);
        at = g_m.timing.hpos;
        guard++;
    }
    CHECK(den(&g_m)->colour[1] == 0x00F0u && g_m.timing.vpos == 100u,
          "the Copper's MOVE to COLOR01 lands on line 100, at a colour clock the test "
          "OBSERVES - no prediction of Copper timing enters the oracle");
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    {
        int before_ok = 1;
        int after_ok = 1;

        for (i = 258u; i < 4u * (unsigned)at; i++) {
            if (line.colour[i] != 0x0F00u) {
                before_ok = 0;
            }
        }
        for (i = 4u * (unsigned)at; i < 2u * 449u; i++) {
            if (line.colour[i] != 0x00F0u) {
                after_ok = 0;
            }
        }
        CHECK(line.vpos == 100u && before_ok && after_ok,
              "*** a Copper MOVE to COLOR01 at colour clock w changes the emitted "
              "colour from period 4w ONWARD, and NOT ONE PERIOD BEFORE: every period "
              "of the line up to 4w - 1 carries the old $0F00 and every period from 4w "
              "carries the new $00F0. This is the whole of the Exec v1.4 Sec 18.3 "
              "option-(b) decision made visible - the machine reproduces a mid-line "
              "palette change at PIXEL granularity, with no change list and no "
              "end-of-line snapshot (ADR-0037 D5, Annex A.1 condition 3 dissolved)");
    }
}

/* ================================================================== *
 * GROUP 10 - no data (D8.10)
 * ================================================================== */
static void test_group10_no_data(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned i;
    int ok;

    printf("test_group10_no_data\n");

    /* BPU = 0: "Shows only a background color; no playfield is visible" */
    CHECK(stage(&g_m, BPU(0)), "a machine composes with BPU = 0");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0123u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    /* One whole line with the colours already in place: `stage` leaves
     * the machine AT hpos 0, whose four periods are emitted by the tick
     * that took it there - before these two writes. */
    CHECK(finish_line(&g_m), "one settling line passes");
    code_word(words, 0x3Fu);
    CHECK(probe_word(&g_m, words, &line), "all six latches loaded with BPU = 0");
    ok = 1;
    for (i = 0u; i < line.units; i++) {
        if (line.colour[i] != 0x0123u || line.code[i] != 0u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** BPU = 0 shows COLOR00 across the WHOLE line, inside the window as well "
          "as outside, with planar code 0 everywhere - node0068's Table 3-5: \"Shows "
          "only a background color; no playfield is visible\". The six latches are "
          "loaded and the serializers are shifting; BPU masks at the tap");

    /* BPU = 7: "Value not used" - convention C-DN3, CC-14's mirror.
     * [R0556 / ADR-0037 Amendment A2, RATIFIED 2026-11-08: C-DN3's BPU = 7
     * clause RE-DECIDED, rewritten where it lives. Was: "BPU = 7 masks EVERY
     * plane and shows only the background" over the whole line. Now: in
     * LORES six planes are decoded - with all six latches set, the word's
     * first pixel shows code $3F and, HOMOD = 0, the EHB colour of COLOR31
     * halved (D-A2 item 3); in HIRES every plane is still masked. The
     * release's own cases (HAM, EHB, DPF, collision) are in
     * releases/R0556_Spooky_Missing_Pictures/tests/host/.] */
    CHECK(stage(&g_m, BPU(7)), "a machine composes with BPU = 7 (lores)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0123u);
    chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 31u), 0x0ECAu);
    CHECK(finish_line(&g_m), "one settling line passes");
    code_word(words, 0x3Fu);
    CHECK(probe_word(&g_m, words, &line), "all six latches loaded with BPU = 7");
    CHECK(line.code[pixel_period(0u, 0u, 0)] == 0x3Fu
          && line.colour[pixel_period(0u, 0u, 0)] == (uint16_t)((0x0ECAu >> 1) & 0x0777u)
          && line.colour[pixel_period(0u, 0u, 0) + 1u] == (uint16_t)((0x0ECAu >> 1) & 0x0777u)
          && line.colour[pixel_period(1u, 0u, 0)] == 0x0123u,
          "*** C-DN3 as rewritten (ADR-0037 A2): lores BPU = 7 decodes SIX planes - the "
          "word's first pixel carries code $3F and, HOMOD = 0, extra half-brite's "
          "COLOR31 halved ($0765); the next pixel is the background again");
    CHECK(stage(&g_m, (uint16_t)(BPU(7) | BPLCON0_HIRES)), "a machine composes with BPU = 7 (hires)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0123u);
    CHECK(finish_line(&g_m), "one settling line passes");
    code_word(words, 0x3Fu);
    CHECK(probe_word(&g_m, words, &line), "all six latches loaded with hires BPU = 7");
    ok = 1;
    for (i = 0u; i < line.units; i++) {
        if (line.colour[i] != 0x0123u || line.code[i] != 0u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** hires BPU = 7 still masks EVERY plane and shows only the background - "
          "C-DN3's hires clause, unchanged by ADR-0037 A2 (and CC-14 still fetches "
          "nothing there). Trigger: C-DN3's row as rewritten");

    /* Planes above BPU are ignored though the latches hold data. */
    CHECK(stage(&g_m, BPU(2)), "a machine composes with BPU = 2");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }
    code_word(words, 0x3Fu);
    CHECK(probe_word(&g_m, words, &line), "all six latches loaded with BPU = 2");
    CHECK(line.code[pixel_period(0u, 0u, 0)] == 0x03u
              && line.colour[pixel_period(0u, 0u, 0)] == 0x0103u
              && g_m.chipset.bpl_dat[5] == 0x8000u,
          "*** planes above BPU are ignored although bpl_dat STILL HOLDS THEIR DATA: "
          "a BPU code \"names PLANES 1 through n and no other\" (F-DN2's Table 3-5), "
          "so the code is 3 and not 63. BPU is a DISPLAY decision, not a loading one - "
          "den_load reloads all six whatever BPU says (ADR-0037 D3 step 0)");

    /* A dry serializer: sixteen pixels of data, then background (C-DN5). */
    CHECK(stage(&g_m, BPU(1)), "a machine composes with BPU = 1 and no bitplane DMA");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    words[0] = 0xFFFFu;
    words[1] = 0u; words[2] = 0u; words[3] = 0u; words[4] = 0u; words[5] = 0u;
    CHECK(probe_word(&g_m, words, &line), "one CPU-written BPL1DAT with BPLEN off");
    ok = 1;
    for (i = 0u; i < 32u; i++) {
        if (line.colour[LOAD_FIRST_PERIOD + i] != 0x0FFFu) {
            ok = 0;
        }
    }
    for (i = 32u; i < 64u; i++) {
        if (line.colour[LOAD_FIRST_PERIOD + i] != 0x0000u) {
            ok = 0;
        }
    }
    CHECK(ok && g_m.chipset.dmacon == 0x0000u,
          "*** with BPLEN OFF and BPU = 1, one CPU-written BPL1DAT gives EXACTLY "
          "SIXTEEN LORES PIXELS of data - thirty-two hires periods - and then the "
          "background: a serializer with no reload runs dry and emits 0, so the code "
          "is 0 and COLOR00 shows. CONVENTION C-DN5, over a corpus silence: node00BE's "
          "\"vertical bar\" sentence is about SPRITES (F-DN17) and is R0428's. "
          "Trigger: a hardware capture of a BPLEN-off display with BPU != 0");
    CHECK(line.colour[LOAD_FIRST_PERIOD + 30u] == 0x0FFFu
              && line.colour[LOAD_FIRST_PERIOD + 31u] == 0x0FFFu
              && line.colour[LOAD_FIRST_PERIOD + 32u] == 0x0000u,
          "*** and the SIXTEENTH lores pixel is TWO IDENTICAL PERIODS like the other "
          "fifteen (Gate 2 attempt 1's B3): ADR-0037 D3 step 1 states the serializer "
          "as two cases with a HELD output latch, so the odd period of a lores pixel "
          "does nothing at all. A 'shift every other period' reading would have "
          "dropped this one period, and only this one");

    /* Hires with BPU = 6 and CPU-written planes 5 and 6 (attempt 1's C1). */
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HIRES | BPU(6))),
          "a machine composes in HIRES with BPU = 6");
    for (i = 0u; i < 32u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + i));
    }
    code_word(words, 0x30u);            /* planes 5 and 6 only */
    CHECK(probe_word(&g_m, words, &line), "planes 5 and 6 written by hand, in hires");
    CHECK(line.code[pixel_period(0u, 0u, 1)] == 0x30u,
          "*** HIRES with BPU = 6 and CPU-written BPL5DAT/BPL6DAT SERIALIZES planes 5 "
          "and 6: Denise has six serializers and reads no resolution bit when it loads "
          "them. The 16-colour hires limit of Table 3-18 is the FETCH pattern's - "
          "F-BP12 gives hires cells for planes 4, 2, 3, 1 and none for 5 and 6 - not a "
          "rule of Denise's, and ADR-0037 D4 (Gate 2 attempt 1's C1) pins the "
          "register-level behaviour rather than modelling the emergent limit as a law");
}

/* ================================================================== *
 * GROUP 11 - invariance, reset and the line lengths (D8.11)
 * ================================================================== */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    return (am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)
        && memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) == 0
        && memcmp(&a->timing, &b->timing, sizeof(a->timing)) == 0;
}

static void test_group11_invariance(void)
{
    am_display_line_t line;
    unsigned i;
    unsigned line_index;
    int ok;

    printf("test_group11_invariance\n");

    /* ---- reset ---- */
    CHECK(compose(&g_m) == AM_OK && am_machine_reset(&g_m) == AM_OK,
          "a machine composes and RESETS - am_machine_init does not reset, and this "
          "assertion is about am_machine_reset's own twenty colour clocks");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_units == 80u,
          "*** den_units is EIGHTY immediately after am_machine_reset, and that is not "
          "a defect to be fixed but the reset's own tick structure (ADR-0037 D1, Gate "
          "2 attempt 3's B1): reset performs twenty colour clocks - four vector "
          "fetches plus Table 8-14's 12-CCK remainder - and enter_one_cck ticks the "
          "TIMING before the chipset, so those twenty are hpos 1 to 20 and each emits "
          "four hires periods");
    ok = (den(&g_m)->den_sr_left == 0u && den(&g_m)->den_out == 0u
          && den(&g_m)->den_hold == 0u && den(&g_m)->den_cur == 0u
          && den(&g_m)->den_line_vpos == 0u && den(&g_m)->den_done_units == 0u
          && den(&g_m)->den_done_vpos == 0u && den(&g_m)->bplcon1 == 0u
          && den(&g_m)->bplcon2 == 0u);
    for (i = 0u; i < 32u; i++) {
        if (den(&g_m)->colour[i] != 0u) {
            ok = 0;
        }
    }
    for (i = 0u; i < 6u; i++) {
        if (den(&g_m)->den_sr[i] != 0u) {
            ok = 0;
        }
    }
    {   /* R0551 / ADR-0037 A1 (D7-A1): den_hist is replaced in place by the pending-load state den_dl; every byte of it is 0 after
         * reset (no word pending, both bits-left counts 0) - the zero it replaces, re-derived */
        static const am_den_dl_t zero_dl;
        if (memcmp(&den(&g_m)->den_dl, &zero_dl, sizeof zero_dl) != 0) {
            ok = 0;
        }
    }
    for (i = 0u; i < AM_CHIPSET_DEN_LINE_PERIODS; i++) {
        if (den(&g_m)->den_line[0][i] != 0u || den(&g_m)->den_line[1][i] != 0u
                || den(&g_m)->den_code[0][i] != 0u || den(&g_m)->den_code[1][i] != 0u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "...and EVERY OTHER ADR-0037 D1 field is zero after reset, the two 912-entry "
          "line buffers included: the twenty reset colour clocks emit eighty periods "
          "of code 0 and colour $000, because the serializers are dry and COLOR00 is "
          "0. Convention C-DN6 over a corpus silence; trigger, a source stating a "
          "non-zero reset value");
    line = line_of(&g_m);
    /* R0518 (ADR-0066 D3; Amends ADR-0037 D5): the accessor's borrowed
     * pointers into Denise's buffers are replaced by the row ring, so before
     * the first line boundary there is no row at all - the reader REFUSES
     * and the caller's zeroed view stays empty. */
    {
        am_display_line_t probe;
        memset(&probe, 0, sizeof(probe));
        CHECK(am_machine_last_row(&g_m, &probe) != AM_OK && probe.units == 0u
                  && line.units == 0u && line.vpos == 0u && line.colour == NULL,
              "R0518: before the first line boundary the row ring is EMPTY - the reader "
              "refuses, which is the same truth the accessor told: no line has completed");
    }
    CHECK(line.units == 0u && line.vpos == 0u,
          "*** and BEFORE THE FIRST LINE BOUNDARY the accessor reports the reset state "
          "honestly - units 0, vpos 0, pointers into buffer 1, which den_tick has "
          "never written. A caller that respects `units` reads nothing at all, which "
          "is the truth: no line has completed yet (Gate 2 attempt 4's C4)");

    /* ---- the first published line is 904, then 908 (PAL) ---- */
    CHECK(finish_line(&g_m), "the machine reaches the first line boundary");
    line = line_of(&g_m);
    CHECK(line.units == 904u && line.vpos == 0u,
          "*** the FIRST published line is 904 periods and not 908, on PAL and on "
          "NTSC alike: enter_one_cck ticks the timing before the chipset, so hpos 0 of "
          "line 0 is the ONE COLOUR CLOCK NO ENGINE EVER OBSERVES, and line 0 emits "
          "226 colour clocks. It is INHERITED - the same structural fact the VERTB "
          "first-frame gap rests on - not a Denise rule (Gate 2 attempt 3's B1)");
    CHECK(finish_line(&g_m), "and the next");
    line = line_of(&g_m);
    CHECK(line.units == 908u && line.vpos == 1u,
          "...and every later PAL line is 908: 227 colour clocks x 4, COUNTED by "
          "den_tick, never queried from the timing");
    {
        int lengths_ok = 1;
        int vpos_ok = 1;

        for (line_index = 2u; line_index < FRAME_LINES + 3u; line_index++) {
            uint16_t expect = (uint16_t)(line_index % FRAME_LINES);

            if (!finish_line(&g_m)) {
                lengths_ok = 0;
                break;
            }
            line = line_of(&g_m);
            if (line.units != 908u) {
                lengths_ok = 0;
            }
            if (line.vpos != expect) {
                vpos_ok = 0;
            }
        }
        CHECK(lengths_ok, "every PAL line of a whole frame publishes 908 periods");
        CHECK(vpos_ok,
              "*** and each publishes THE FINISHED LINE'S OWN vpos ACROSS THE FRAME "
              "WRAP - line 311 is published as 311 and not as the new frame's 0, "
              "because den_line_vpos is latched when the line STARTS (ADR-0037 D3's "
              "line boundary, Gate 2 attempt 1's C2)");
    }

    /* ---- NTSC's alternating line lengths, with the phase pinned ---- */
    {   /* R0518: NTSC refused (ADR-0066) */
        static am_machine_t r0518_ntsc;
        memset(&r0518_ntsc, 0, sizeof(r0518_ntsc));
        CHECK(am_machine_init_with_profile(&r0518_ntsc, &am_machine_profile_a500_ntsc) == AM_ERROR_INVALID_ARGUMENT
                  && r0518_ntsc.initialized == 0,
              "R0518: the NTSC profile is REFUSED by the new machine (ADR-0066: PAL only)");
    }
#if AM_R0518_NTSC_ADMITTED
    compose_profile(&g_m, &am_machine_profile_a500_ntsc);   /* init AND reset */
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_units == 80u, "an NTSC machine resets the same way");
    CHECK(finish_line(&g_m), "the NTSC machine reaches its first boundary");
    line = line_of(&g_m);
    CHECK(line.units == 904u && line.vpos == 0u,
          "*** the NTSC first line is 904 too - vpos 0 is a SHORT line (227 colour "
          "clocks) and hpos 0 is unobserved, exactly as on PAL");
    CHECK(finish_line(&g_m), "one more NTSC line");
    line = line_of(&g_m);
    CHECK(line.units == 912u && line.vpos == 1u,
          "*** and NTSC line 1 is 912 periods: \"Every other line is a long line (228 "
          "color clocks)\" (F-DN16), and the model's LINE FLOP - reset to 0, toggled "
          "at every line wrap (R0431/ADR-0040; this named vpos's parity, which was "
          "the mechanism until then and is still the outcome under LACE = 0) - makes "
          "line 1 the long one. The phase is PINNED here "
          "rather than assumed (Gate 2 attempt 4's C4), and 912 is also exactly "
          "AM_CHIPSET_DEN_LINE_PERIODS - the buffers' bound is the longest line the "
          "model can produce");
    CHECK(finish_line(&g_m), "one more NTSC line");
    line = line_of(&g_m);
    CHECK(line.units == 908u && line.vpos == 2u,
          "...and NTSC line 2 is 908 again - the alternation, with den_done_units "
          "following the timing without ever asking it");

    /* ---- a machine that writes no Denise register shows $000 ---- */
#endif /* AM_R0518_NTSC_ADMITTED */
    CHECK(compose(&g_m) == AM_OK, "a machine composes and writes no Denise register");
    park_the_copper(&g_m);
    CHECK(run_to_completed_line(&g_m, 100u), "and runs a hundred lines");
    line = line_of(&g_m);
    ok = 1;
    for (i = 0u; i < line.units; i++) {
        if (line.colour[i] != 0x0000u || line.code[i] != 0u) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** a machine that never writes a Denise register displays $000 everywhere "
          "- black, which is what an unprogrammed A500 shows before Kickstart sets its "
          "colours. Every colour register resets to 0 (C-DN6) and COLOR00 is what both "
          "the border and an empty playfield select");

    /* ---- cross-instance determinism over a whole PAL frame ---- */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    {
        am_machine_t *pair[2];
        unsigned k;

        pair[0] = &g_a;
        pair[1] = &g_b;
        for (k = 0u; k < 2u; k++) {
            am_machine_t *m = pair[k];

            put(m, COPPER_LIST + 0u, 0x0102u);       /* MOVE $0102, BPLCON1 */
            put(m, COPPER_LIST + 2u, 0x0004u);
            put(m, COPPER_LIST + 4u, 0x0180u);       /* MOVE $0180, COLOR00 */
            put(m, COPPER_LIST + 6u, 0x0F0Fu);
            put(m, COPPER_LIST + 8u, 0xFFFFu);
            put(m, COPPER_LIST + 10u, 0xFFFEu);
            for (i = 0u; i < 64u; i++) {
                put(m, PLANE_BASE + 2u * i, (uint16_t)(0x1234u + i));
                put(m, SPR_DATA + 2u * i, (uint16_t)(0x4321u + i));
            }
            chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
            chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
            (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
            chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTH,
                       (uint16_t)((PLANE_BASE >> 16) & 0x0007u));
            chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTL, (uint16_t)(PLANE_BASE & 0xFFFEu));
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)BPU(2));
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2, 0x0024u);
            chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
            chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0xF4C1u);
            chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
            chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
            chip_write(m, AM_CHIPSET_CUSTOM_SPR0PTL, (uint16_t)(SPR_DATA & 0xFFFEu));
            for (i = 0u; i < 32u; i++) {
                chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                           (uint16_t)(0x0ABCu + i));
            }
            chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                       (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN
                                  | DMACON_COPEN | DMACON_SPREN | DMACON_BLTEN));
        }
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "identically configured, they are byte-identical before the frame");
    for (line_index = 0u; line_index < FRAME_LINES; line_index++) {
        (void)elapse(&g_a, LINE_CCK);
        (void)elapse(&g_b, LINE_CCK);
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and byte-identical after a WHOLE PAL FRAME - 70,824 colour clocks with "
          "display DMA, a Copper list writing BPLCON1 and COLOR00 mid-frame, and "
          "sprite DMA all live. Denise's 5,616 bytes are scalars and fixed arrays in "
          "am_chipset_t, the two line buffers included, so the fifteen cross-instance "
          "memcmp determinism suites cover the whole new block for nothing (ADR-0037 "
          "D1, ADR-0028's argument for the fourth time)");
    den_sync(&g_a);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_a)->den_done_units == 908u && den(&g_a)->den_units <= 908u,
          "...and the frame really did run: the last completed line is a full 908 "
          "periods and the line being built is inside the bound");
}

/* ================================================================== *
 * GROUP 12 - the structural obligations' runtime face (D8.12)
 * ================================================================== *
 *
 * The obligations themselves - den_tick's position by name, den_load's
 * two sites, the COLOR mask at the write, every D1 reset line, the
 * den_units bound and ADR-0036's own check still untouched - are
 * tests/check_denise_structure.sh, because each is a property of where
 * code SITS and no running machine can assert it. What CAN be asserted
 * here is the RUNTIME CONSEQUENCE of each, and the decode this release
 * adds.
 */
static void test_group12_structural_consequences(void)
{
    unsigned i;
    int ok;

    printf("test_group12_structural_consequences\n");

    /* ---- the thirty-four decode rows, through $DFF000 ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    CHECK(bus_write16(&g_m, REG_BPLCON1, 0x1234u) == AM_OK
              && den(&g_m)->bplcon1 == 0x1234u
              && bus_write16(&g_m, REG_BPLCON2, 0x5678u) == AM_OK
              && den(&g_m)->bplcon2 == 0x5678u,
          "$DFF102 BPLCON1 and $DFF104 BPLCON2 are live write registers and store the "
          "word WHOLE - PF2P/PF1P (BPLCON2 bits 5-0) are stored for R0428 and read by "
          "nothing here (ADR-0037 D7)");
    ok = 1;
    for (i = 0u; i < 32u; i++) {
        if (bus_write16(&g_m, REG_COLOR(i), (uint16_t)(0xF000u + 0x0111u * (i & 7u)
                                                       + i)) != AM_OK) {
            ok = 0;
        }
        if (den(&g_m)->colour[i] != (uint16_t)((0x0111u * (i & 7u) + i) & 0x0FFFu)) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** all THIRTY-TWO colour registers $180-$1BE are live write registers and "
          "each stores twelve bits - the top nibble of every write is dropped, which "
          "is ADR-0037 D1's mask and convention C-DN6");
    ok = 1;
    for (i = 0u; i < 32u; i++) {
        if (bus_read16(&g_m, REG_COLOR(i)) != 0x0000u) {
            ok = 0;
        }
    }
    CHECK(ok && bus_read16(&g_m, REG_BPLCON1) == 0x0000u
              && bus_read16(&g_m, REG_BPLCON2) == 0x0000u,
          "...and every one of the thirty-four is WRITE-ONLY: a read is a direction "
          "mismatch and falls to the window's placeholder. \"Only by looking at the "
          "screen can you find out the contents of each color register\" (F-DN4)");
    {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;
        int ecs_clean = 1;

        uint8_t clx_sel = 0xFFu;
        uint8_t clx_cls = 0xFFu;
        uint8_t clxdat_sel = 0xFFu;
        uint8_t clxdat_cls = 0xFFu;

        (void)am_chipset_custom_decode(0x0106u, &sel, &cls);
        ecs_clean = (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        (void)am_chipset_custom_decode(0x01E4u, &sel, &cls);
        ecs_clean = ecs_clean && (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        (void)am_chipset_custom_decode(0x007Cu, &sel, &cls);
        ecs_clean = ecs_clean && (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        (void)am_chipset_custom_decode(0x01F6u, &sel, &cls);
        ecs_clean = ecs_clean && (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        (void)am_chipset_custom_decode(0x0098u, &clx_sel, &clx_cls);
        (void)am_chipset_custom_decode(0x000Eu, &clxdat_sel, &clxdat_cls);
        CHECK(ecs_clean,
              "*** and THREE NEIGHBOURS STAY UNCLAIMED, each for its own named reason: "
              "BPLCON3 $106, DIWHIGH $1E4 and DENISEID $07C are ECS and absent on the "
              "8362 (F-DN1, Roadmap Sec 12). $1F6 stays the permanent witness. R0429 "
              "CLAIMED the other two of R0427's five (ADR-0039 D2), so this check names "
              "three - the claim correction that release's own D5 prescribes");
        CHECK(clx_cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE
                  && clxdat_cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT,
              "*** ...and CLXCON $098 now decodes as a WRITE register and CLXDAT $00E "
              "as the READ_EFFECT class's SECOND member (R0429, ADR-0039 D2; the first "
              "is DSKBYTR $01A). What they DO is tests/machine/test_denise_collisions.c's "
              "to assert; that they decode at all is what this suite records, because "
              "it is what changed underneath R0427's own claim");
        CHECK(bus_write16(&g_m, REG_BPLCON3, 0xFFFFu) == AM_OK
                  && bus_write16(&g_m, REG_DIWHIGH, 0xFFFFu) == AM_OK
                  && bus_read16(&g_m, REG_DENISEID) == 0x0000u,
              "...and all three ECS registers still answer the window's placeholder in "
              "both directions - which is what keeps the ECS extension additive");
    }

    /* ---- den_load's two sites: C-DN7's two loads in one colour clock ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes for the double-load check");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0x00FFu);
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    /*
     * R0551 / ADR-0037 Amendment A1 (D1-A1, D7-A1; C-DN7 annotated): RE-DERIVED WHERE THEY LIVE. The three assertions below read
     * the serializer's state, which A1 changes: a BPL1DAT write now QUEUES a pending word and the serializer loads it 6 + 2*d
     * periods later (here d = 0: age 6, in period 2 of the second colour clock after the write, which in lores shifts once there).
     * The superseded assertions, kept as the record: "den_sr[0] == 0x00FF && den_sr_left == 16" right after the write;
     * "den_sr_left == 14" one colour clock later; "den_sr[0] == 0x0F0F && den_sr_left == 16" right after a second write mid-word.
     * What they asserted about the hardware is unchanged and asserted again from the new state: one conversion per plane-1 write
     * (F-DN5, node0023), two lores pixels per colour clock (F-DN6), and a mid-word write replacing the word (C-DN7) - at the load.
     */
    CHECK(den(&g_m)->den_dl.n == 1u && den(&g_m)->den_dl.w[0][0] == 0x00FFu && den(&g_m)->den_dl.age[0] == 0u
              && den(&g_m)->den_dl.pend[0] == 3u && den(&g_m)->den_sr_left == 0u,
          "a BPL1DAT write triggers the conversion - \"The parallel-to-serial conversion is triggered whenever bitplane #1 is "
          "written\" (F-DN5, node0023) - by queueing the six words as one pending entry, pending for both parities "
          "(R0551, ADR-0037 A1: the serializer loads it 6 + 2*d periods later)");
    CHECK(elapse(&g_m, 1u), "one colour clock passes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_dl.n == 1u && den(&g_m)->den_dl.age[0] == 4u && den(&g_m)->den_sr_left == 0u,
          "...and after one colour clock the word is still pending, four hires periods old (its load is at age 6)");
    CHECK(elapse(&g_m, 1u), "a second colour clock passes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_dl.n == 0u && den(&g_m)->den_sr[0] == 0x01FEu && den(&g_m)->den_sr_left == 15u,
          "...it loads at age 6, in the clock's third period, and that period shifts once: sixteen bits less one remain");
    CHECK(elapse(&g_m, 1u), "a third colour clock passes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_sr_left == 13u && den(&g_m)->den_sr[0] == 0x07F8u,
          "...and one colour clock spends TWO of them in lores - two lores pixels per "
          "colour clock (F-DN6)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL1DAT, 0x0F0Fu);
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_dl.n == 1u && den(&g_m)->den_dl.w[0][0] == 0x0F0Fu && den(&g_m)->den_sr[0] == 0x07F8u,
          "a second BPL1DAT write MID-WORD queues its own conversion and leaves the shifting word alone until it loads "
          "(C-DN7 as annotated by ADR-0037 A1)");
    CHECK(elapse(&g_m, 2u), "two colour clocks pass");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->den_dl.n == 0u && den(&g_m)->den_sr[0] == 0x1E1Eu && den(&g_m)->den_sr_left == 15u,
          "*** ...and at its load (age 6) it REPLACES the serializers and restarts the sixteen: convention C-DN7, and the "
          "reason den_load is a DIRECT CALL from two sites rather than a per-colour-clock flag (ADR-0037 D6) - a "
          "flag would merge a DMA landing and a same-colour-clock Copper MOVE into one "
          "load, and node0023 triggers a conversion on EACH write");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPL2DAT, 0xAAAAu);
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(g_m.chipset.bpl_dat[1] == 0xAAAAu && den(&g_m)->den_sr[1] == 0x0000u,
          "...while a BPL2DAT write stores the latch and triggers NOTHING - only plane "
          "1's write signals \"the completion of all bitplanes for that word\"");

    /* ---- the den_units bound, over a whole frame ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes for the bound check");
    park_the_copper(&g_m);
    ok = 1;
    for (i = 0u; i < FRAME_LINES * LINE_CCK; i++) {
        (void)elapse(&g_m, 1u);
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): the bound is read at EVERY
                           * clock, so the sync is per clock too */
        if (den(&g_m)->den_units > AM_CHIPSET_DEN_LINE_PERIODS) {
            ok = 0;
        }
    }
    CHECK(ok,
          "*** den_units never exceeds AM_CHIPSET_DEN_LINE_PERIODS = 912 at any colour "
          "clock of a whole PAL frame - the ADR-0037 D3 bound, whose guard in the emit "
          "step is DEFENSIVE AND UNREACHABLE (912 is 4 x 228, the longest line either "
          "profile produces, and the boundary resets the counter every hpos 0), and is "
          "named as such rather than presented as a rule");

    printf("  [note] ADR-0037 D8's obligation 12 proper - den_tick after spr_tick and\n"
           "         before blt_tick BY NAME, den_load at exactly two sites, the COLOR\n"
           "         mask at the write, every D1 reset line, the den_units bound and\n"
           "         ADR-0036's own check still green and untouched - is\n"
           "         tests/check_denise_structure.sh, which `verify` runs immediately\n"
           "         after this suite.\n");
}

/* ================================================================== */
int main(void)
{
    printf("R0427 Denise playfield - Custom Chipset acceptance suite\n");
    printf("ADR-0037 D1-D7; the twelve groups of "
           "specs/denise_playfield_implementation.md S-9,\n"
           "one per D8 Gate 4 obligation\n\n");

    test_group1_listings();
    test_group2_figure_3_4();
    test_group3_dual_playfield();
    test_group4_ham();
    test_group5_ehb();
    test_group6_scroll();
    test_group7_window();
    test_group8_timing();
    test_group9_midline_colour();
    test_group10_no_data();
    test_group11_invariance();
    test_group12_structural_consequences();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL DENISE PLAYFIELD CHECKS PASSED\n");
        return 0;
    }
    printf("%d DENISE PLAYFIELD CHECK(S) FAILED\n", g_failures);
    return 1;
}
