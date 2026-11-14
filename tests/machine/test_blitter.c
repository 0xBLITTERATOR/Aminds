/*
 * test_blitter.c
 *
 * Host-Side Automated Validation for R0426 - Custom Chipset: THE
 * BLITTER (ADR-0036, RATIFIED by Francesco 2026-09-02 after a blind
 * Opus Gate 2 PASS WITH CONDITIONS). Same tiny, dependency-free
 * [PASS]/[FAIL] style as every other test file here.
 *
 * The EIGHT groups below are the eight of
 * releases/R0426_Blitter/specs/blitter_implementation.md Sec S-8, in
 * its order, and that table maps each of ADR-0036 D11's seven Gate 4
 * obligations onto the group that discharges it. Obligation 7 (the
 * structural checks) is tests/check_blitter_structure.sh, not this
 * file, because it is a grep-level check on the SOURCE and not on a
 * running machine - check_bus_discipline.sh's own shape.
 *
 * WHAT IS UNDER TEST. The blitter is the model's LAST Agnus DMA engine
 * and its FOURTH engine class, and four genuinely new shapes ride with
 * it - every assertion below is about one of them:
 *
 *   NO SLOT OF ITS OWN       it takes any slot the five fixed engines
 *                            leave open this colour clock, so its bus
 *                            behaviour is a function of every other
 *                            engine's (ADR-0036 D6)
 *   A YIELD RULE ABOUT THE   BLTPRI = 0 releases the next OPEN slot, at
 *   68000                    either parity, after three consecutive
 *                            COLOUR CLOCKS unsatisfied (D7 as amended by
 *                            A2, R0496, C-BL22) - the first decision any
 *                            engine in this model has made ABOUT the CPU
 *   THE SECOND STORAGE       am_memory_storage_write16 at a
 *   WRITER                   program-chosen address stream (D5)
 *   LIVE STATUS              BBUSY, BZERO, the BLIT interrupt and the
 *                            Copper's BFD gate expose the blit's
 *                            progress to a running program (D8)
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   1. THE MANUAL'S OWN WORDS AND TABLES, quoted at the assertion that
 *      rests on them: node0127's Table 6-2 TRANSCRIBED VERBATIM below
 *      (group 2 compares the model against the printed rows entry by
 *      entry, and where the model DEPARTS the departure is asserted as
 *      the recorded convention it is); node012A's cost formula and its
 *      four-ticks/eight-ticks rule; node0122's four worked fill words;
 *      node011F's Figure 6-4 "alternative but more subtle way", whose
 *      two forms must produce identical rows; node011C's minterm truth
 *      table; node0129's line setup; node0020's pointer-continuation
 *      sentence; node0123's BBUSY and its double-btst idiom; node0126's
 *      BZERO; node0036's BLIT bit; node012B's priority order and
 *      three-denials rule; node002F's BLTPRI.
 *   2. THE THREE EXECUTABLE LISTINGS OF CHAPTER 6, run AS PROGRAMS on
 *      the model's own 68000 (group 7): clearmem.asm (node02DE) in both
 *      the corpus footnote's corrected `d1` form and AS PRINTED,
 *      simpleline.asm (node02DF) in all eight octants, rotatebits.asm
 *      (node02E0) for several bit numbers. These are the strongest
 *      oracle in the release: they were written by Commodore, they run
 *      on real hardware, and nothing in them was authored here.
 *   3. ADR-0036's own decisions D1-D8. Where a decision is a CONVENTION
 *      (C-BL1 .. C-BL22) or a RENDERING the ADR's text needed to
 *      compile at all, the assertion SAYS SO in its own message, so the
 *      divergence stays visible in the test output and not only in a
 *      document.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED:
 *
 *   - ANY ECS BEHAVIOUR. BLTCON0L $05A, BLTSIZV $05C and BLTSIZH $05E
 *     stay on the window's placeholder (Roadmap Sec 12); group 1
 *     asserts that they DO, which is what keeps the extension additive.
 *   - THE HARDWARE'S LINE LENGTH. Every timing assertion here is on the
 *     MODEL's grid, whose REFRESH class is three slots. CC-24's fourth
 *     refresh slot is unplaced (R0414), and ADR-0036 D6 records that
 *     the model therefore offers a blit one more open odd slot per scan
 *     line than the hardware would. Nothing below claims otherwise.
 *   - REGISTER READ-BACK of the twenty write-only blitter registers.
 *     C-BL10 leaves that to the window placeholder's owner, the display
 *     milestone; group 1 asserts today's answer and names it as the
 *     placeholder rather than as a blitter decision.
 *   - BARE-METAL TARGET VALIDATION. R0426 is host-side only, and any
 *     target step is Francesco's alone.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Agnus. Disclosed per R0402 S-6's
 * precedent.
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
 * The TWENTY addresses this release adds (ADR-0036 D2), spelled as
 * literals from node0060's own address table: a test that imports its
 * oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_BLTCON0  0x00DFF040u
#define REG_BLTCON1  0x00DFF042u
#define REG_BLTAFWM  0x00DFF044u
#define REG_BLTALWM  0x00DFF046u
#define REG_BLTCPTH  0x00DFF048u
#define REG_BLTCPTL  0x00DFF04Au
#define REG_BLTBPTH  0x00DFF04Cu
#define REG_BLTBPTL  0x00DFF04Eu
#define REG_BLTAPTH  0x00DFF050u
#define REG_BLTAPTL  0x00DFF052u
#define REG_BLTDPTH  0x00DFF054u
#define REG_BLTDPTL  0x00DFF056u
#define REG_BLTSIZE  0x00DFF058u
#define REG_BLTCON0L 0x00DFF05Au   /* ECS - stays the placeholder */
#define REG_BLTSIZV  0x00DFF05Cu   /* ECS - stays the placeholder */
#define REG_BLTSIZH  0x00DFF05Eu   /* ECS - stays the placeholder */
#define REG_BLTCMOD  0x00DFF060u
#define REG_BLTBMOD  0x00DFF062u
#define REG_BLTAMOD  0x00DFF064u
#define REG_BLTDMOD  0x00DFF066u
#define REG_BLTCDAT  0x00DFF070u
#define REG_BLTBDAT  0x00DFF072u
#define REG_BLTADAT  0x00DFF074u
#define REG_BLTDDAT  0x00DFF000u   /* node001C: "cannot be read by the micro" */

#define REG_DMACONR  0x00DFF002u
#define REG_DMACON   0x00DFF096u
#define REG_INTREQR  0x00DFF01Eu
#define REG_INTREQ   0x00DFF09Cu
#define REG_INTENA   0x00DFF09Au

/* Copper MOVE destinations are OFFSETS (IR1 bits 8-1, F-CP2). */
#define OFF_BLTSIZE  0x0058u
#define OFF_BLTCON0  0x0040u
#define OFF_COPCON   0x002Eu

/* F-AG5's Table 7-6, transcribed. */
#define DMACON_SET   0x8000u
#define DMACON_BLTPRI 0x0400u
#define DMACON_DMAEN 0x0200u
#define DMACON_BPLEN 0x0100u
#define DMACON_COPEN 0x0080u
#define DMACON_BLTEN 0x0040u
#define DMACON_SPREN 0x0020u

/* node0036: BLIT is INTREQ bit 6, level 3. */
#define INT_BLIT     0x0040u
#define INT_SETCLR   0x8000u
#define INT_INTEN    0x4000u

/* node001A's BLTCON0/BLTCON1 maps, transcribed (F-BL2/F-BL3). */
#define USEA 0x0800u
#define USEB 0x0400u
#define USEC 0x0200u
#define USED 0x0100u
#define EFE  0x0010u
#define IFE  0x0008u
#define FCI  0x0004u
#define DESC 0x0002u
#define LINEM 0x0001u
#define SIGNF 0x0040u
#define SUD  0x0010u
#define SUL  0x0008u
#define AUL  0x0004u
#define SING 0x0002u

/* The 18-bit word pointer's live field (F-BL5, BPLxPT's shape). */
#define PT_MASK      0x0007FFFEu

/* Chip-RAM layout for the datapath groups. */
#define BUF_A        0x00008000u
#define BUF_B        0x00008400u
#define BUF_C        0x00008800u
#define BUF_D        0x00008C00u
#define COPPER_PARK  0x00002800u
#define COPPER_LIST  0x00002000u
#define SPR_DATA     0x00003000u

/* PAL: 227 CCK per line, 312 lines. */
#define LINE_CCK     227u
#define FRAME_LINES  312u

/* The reset posture every listing in group 7 boots from. */
#define INITIAL_SSP  0x00020000u
#define PROGRAM_BASE 0x00010000u
#define HALT_ADDR    0x0001F000u

/* ------------------------------------------------------------------ *
 * Harness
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
 * The two write paths, exactly as R0410's, R0411's, R0412's, R0413's
 * and R0416's suites use them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a blit can be started at an exactly known
 *                  colour clock. Every timing assertion needs that.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives all
 *                  twenty new addresses with it, in both directions.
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
        return 0xEEEEu;     /* a poison the assertions cannot mistake for $0000 */
    }
    return value;
}

static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu;
    }
    return value;
}

/* One word into chip RAM through the UNTIMED storage path, so laying
 * out a buffer costs no machine time. */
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

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE) - the
 * R0411 idiom every chipset suite since has used. Here it matters more
 * than usual: a Copper running from PC 0 through whatever chip RAM
 * holds could MOVE into the very registers under test, and with CDANG
 * clear its $40-$7E writes are blocked but its SLOTS are not.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

/* The 18-bit pointer, composed the way F-BL5 says the halves compose. */
static void set_ptr(am_machine_t *m, uint8_t sel_h, uint8_t sel_l, uint32_t address)
{
    chip_write(m, sel_h, (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, sel_l, (uint16_t)(address & 0xFFFEu));
}

/*
 * The DMA posture every datapath group runs in: DMAEN and BLTEN and
 * NOTHING ELSE. Bitplanes, Copper, sprites, disk and audio are all off,
 * so the only closed slots on the line are the model's three REFRESH
 * positions $01/$03/$05 - which is what makes a step sequence readable.
 */
static void blitter_dma_only(am_machine_t *m)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);   /* clear every bit */
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN));
}

static char step_char(uint8_t kind)
{
    switch (kind) {
    case AM_CHIPSET_BLT_STEP_A:    return 'A';
    case AM_CHIPSET_BLT_STEP_B:    return 'B';
    case AM_CHIPSET_BLT_STEP_C:    return 'C';
    case AM_CHIPSET_BLT_STEP_D:    return 'D';
    case AM_CHIPSET_BLT_STEP_IDLE: return '-';
    default:                       return '.';
    }
}

/*
 * Runs a started blit to its end instant one colour clock at a time,
 * appending one character per EXECUTED STEP - Table 6-2's own notation,
 * which is why AM_CHIPSET_BLT_STEP_IDLE prints as "-". Colour clocks on
 * which the blitter executed nothing (a refresh slot, a denial, a
 * released cycle) contribute NOTHING to the string and are counted
 * separately by the caller when it cares.
 *
 * Returns the number of colour clocks the run took.
 */
static unsigned run_blit(am_machine_t *m, char *out, unsigned cap, unsigned max_cck)
{
    unsigned n = 0u;
    unsigned cck = 0u;

    while (m->chipset.blt_busy != 0u && cck < max_cck) {
        (void)elapse(m, 1u);
        cck++;
        if (m->chipset.blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_NONE
                && (n + 1u) < cap) {
            out[n++] = step_char(m->chipset.blt_step_kind);
        }
    }
    out[n] = '\0';
    return cck;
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

/* ================================================================== *
 * GROUP 1 - the decode (ADR-0036 D2)
 * ================================================================== */
static void test_group1_decode(void)
{
    uint32_t i;
    int all_placeholder;

    printf("test_group1_decode\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);

    /* ---- the twenty WRITE rows, through the historically faithful path ---- */
    CHECK(bus_write16(&g_m, REG_BLTCON0, 0x1234u) == AM_OK
          && g_m.chipset.blt_con0 == 0x1234u,
          "$DFF040 BLTCON0 is a live write register and stores the word WHOLE");
    CHECK(bus_write16(&g_m, REG_BLTCON1, 0x5678u) == AM_OK
          && g_m.chipset.blt_con1 == 0x5678u,
          "$DFF042 BLTCON1 likewise");
    CHECK(bus_write16(&g_m, REG_BLTAFWM, 0x07FFu) == AM_OK
          && g_m.chipset.blt_afwm == 0x07FFu,
          "$DFF044 BLTAFWM - the first word mask");
    CHECK(bus_write16(&g_m, REG_BLTALWM, 0xFFF0u) == AM_OK
          && g_m.chipset.blt_alwm == 0xFFF0u,
          "$DFF046 BLTALWM - the last word mask");

    /*
     * THE FOUR POINTER PAIRS, and the MAP'S ORDER IS C, B, A, D
     * (F-BL1, node0060) while the model's index order is A, B, C, D.
     * Asserting the CROSSING is the point of these four: an
     * implementation that wired $048 to the A pointer would pass every
     * datapath test in this file and be wrong about every program.
     */
    CHECK(bus_write16(&g_m, REG_BLTCPTH, 0x0005u) == AM_OK
          && bus_write16(&g_m, REG_BLTCPTL, 0x1234u) == AM_OK
          && g_m.chipset.blt_pt[2] == 0x00051234u,
          "$DFF048/$04A compose the C pointer (index 2) - PTH bits 18:16, PTL 15:1");
    CHECK(bus_write16(&g_m, REG_BLTBPTH, 0x0003u) == AM_OK
          && bus_write16(&g_m, REG_BLTBPTL, 0x2222u) == AM_OK
          && g_m.chipset.blt_pt[1] == 0x00032222u,
          "$DFF04C/$04E compose the B pointer (index 1)");
    CHECK(bus_write16(&g_m, REG_BLTAPTH, 0x0001u) == AM_OK
          && bus_write16(&g_m, REG_BLTAPTL, 0x4444u) == AM_OK
          && g_m.chipset.blt_pt[0] == 0x00014444u,
          "$DFF050/$052 compose the A pointer (index 0)");
    CHECK(bus_write16(&g_m, REG_BLTDPTH, 0x0007u) == AM_OK
          && bus_write16(&g_m, REG_BLTDPTL, 0x6666u) == AM_OK
          && g_m.chipset.blt_pt[3] == 0x00076666u,
          "$DFF054/$056 compose the D pointer (index 3) - the map's C,B,A,D order "
          "crossed to the model's A,B,C,D exactly once, in the decode");

    /*
     * THE MASK, APPLIED AFTER EVERY WRITE. node011B: "the most
     * significant 13 bits are ignored" (32 - 13 = 19 bits) and "the
     * least significant bit of the address is ignored".
     */
    CHECK(bus_write16(&g_m, REG_BLTAPTH, 0xFFFFu) == AM_OK
          && bus_write16(&g_m, REG_BLTAPTL, 0xFFFFu) == AM_OK
          && g_m.chipset.blt_pt[0] == PT_MASK,
          "a pointer written all-ones is MASKED to $0007FFFE - 19 address bits and no "
          "bit 0, which is what keeps every blitter access inside the 512 KB chip "
          "window BY ARITHMETIC and out of the $C00000 slow-RAM window");

    /* ---- the four modulos, crossed the same way ---- */
    CHECK(bus_write16(&g_m, REG_BLTCMOD, 0x0002u) == AM_OK && g_m.chipset.blt_mod[2] == 2u,
          "$DFF060 BLTCMOD is the C modulo (index 2)");
    CHECK(bus_write16(&g_m, REG_BLTBMOD, 0x0004u) == AM_OK && g_m.chipset.blt_mod[1] == 4u,
          "$DFF062 BLTBMOD is the B modulo (index 1)");
    CHECK(bus_write16(&g_m, REG_BLTAMOD, 0x0006u) == AM_OK && g_m.chipset.blt_mod[0] == 6u,
          "$DFF064 BLTAMOD is the A modulo (index 0)");
    CHECK(bus_write16(&g_m, REG_BLTDMOD, 0x0008u) == AM_OK && g_m.chipset.blt_mod[3] == 8u,
          "$DFF066 BLTDMOD is the D modulo (index 3)");

    /* ---- the three data registers, and the two that have a shifter ---- */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x0000u);   /* ASH 0 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);   /* BSH 0, LINE 0, DESC 0 */
    CHECK(bus_write16(&g_m, REG_BLTCDAT, 0xAAAAu) == AM_OK
          && g_m.chipset.blt_cdat == 0xAAAAu,
          "$DFF070 BLTCDAT is a plain store - C has no shifter (Figure 6-13 draws none)");
    CHECK(bus_write16(&g_m, REG_BLTADAT, 0x0001u) == AM_OK
          && g_m.chipset.blt_adat == 0x0001u && g_m.chipset.blt_a_hold == 0x0001u,
          "$DFF074 BLTADAT writes BOTH the input register and the presented value; "
          "with ASH = 0 the load-time rotation is the identity");
    CHECK(bus_write16(&g_m, REG_BLTBDAT, 0x0001u) == AM_OK
          && g_m.chipset.blt_bdat == 0x0001u && g_m.chipset.blt_b_hold == 0x0001u,
          "$DFF072 BLTBDAT likewise, with BSH = 0");

    /*
     * THE LOAD-TIME ROTATION (node012D: "Shifts are done on immediate
     * data as soon as it is loaded"; node011F's warning that the count
     * that matters is the one in force AT THE LOAD). The FORM is
     * convention C-BL13 - a ROTATION rather than a zero fill, chosen
     * because it is the only form under which the LINE texture keeps
     * all sixteen bits.
     */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0xF000u);   /* BSH = 15 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBDAT, 0x0001u);
    CHECK(g_m.chipset.blt_b_hold == 0x0002u,
          "*** BLTBDAT $0001 with BSH = 15 presents $0002 - ror16($0001,15) - which is a "
          "ROTATION and not a zero-filled shift (convention C-BL13: the corpus fixes "
          "WHEN the shift happens, not its arithmetic; the rotation is what lets "
          "rotatebits.asm keep all sixteen texture bits)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBDAT, 0x0001u);
    CHECK(g_m.chipset.blt_b_hold == 0x0001u,
          "...and CHANGING BSH AFTERWARDS does not re-shift it: the count that matters "
          "is the one at the load (node011F's own warning)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0xF000u);
    CHECK(g_m.chipset.blt_b_hold == 0x0001u,
          "...still $0001 after BSH goes back to 15 - the presented value is a LATCH, "
          "not a derivation");

    /* The direction follows DESC AS OF THE WRITE, and only while LINE = 0. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x1000u);   /* ASH = 1 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);   /* DESC 0, LINE 0 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x0001u);
    CHECK(g_m.chipset.blt_a_hold == 0x8000u,
          "ASH 1, DESC 0: BLTADAT $0001 presents $8000 - rotated RIGHT");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, DESC);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x0001u);
    CHECK(g_m.chipset.blt_a_hold == 0x0002u,
          "ASH 1, DESC 1: the same write presents $0002 - rotated LEFT (C-BL13's "
          "direction clause, attempt-1 condition c10)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, (uint16_t)(DESC | LINEM));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u);
    CHECK(g_m.chipset.blt_a_hold == 0x4000u,
          "...but with LINE = 1 that bit is SING, not DESC, and the LOAD's rotation is "
          "ALWAYS rightward (C-BL13 governs the load in both modes); the pixel's own bit, "
          "ror16(BLTADAT, START) = $8000 >> START, is re-derived at BLTSIZE (ADR-0036 A1, "
          "C-BL20 - asserted in test_blitter_line_kickstart)");

    /* ---- BLTSIZE's decode, F-BL4's two zero cases ---- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((2u << 6) | 3u));
    CHECK(g_m.chipset.blt_width == 3u && g_m.chipset.blt_height == 2u,
          "BLTSIZE decodes w = bits 5-0 and h = bits 15-6 (F-BL4)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, 0x0000u);
    CHECK(g_m.chipset.blt_width == 64u && g_m.chipset.blt_height == 1024u,
          "*** BLTSIZE $0000 is a 1024 x 64-word blit - w = 0 means 64 and h = 0 means "
          "1024 (F-BL4), which is clearmem.asm's own \"do a 1024x64 word blit (128K)\" "
          "and, as printed, its bug");
    CHECK(g_m.chipset.blt_busy == 1u && g_m.chipset.blt_zero == 1u
          && g_m.chipset.blt_word == 0u && g_m.chipset.blt_row == 0u
          && g_m.chipset.blt_a_old == 0u && g_m.chipset.blt_b_old == 0u
          && g_m.chipset.blt_d_pending == 0u && g_m.chipset.blt_line_dot_done == 0u
          && g_m.chipset.blt_deny_count == 0u,
          "the BLTSIZE write sets BBUSY and BZERO and clears the whole pipeline - "
          "including blt_a_old/blt_b_old, because \"For the first word of the blit, "
          "zeros are shifted in\" (node011F)");

    /* ---- the three ECS offsets and BLTDDAT stay the placeholder ---- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    all_placeholder = 1;
    if (bus_write16(&g_m, REG_BLTCON0L, 0xFFFFu) != AM_OK) { all_placeholder = 0; }
    if (bus_write16(&g_m, REG_BLTSIZV, 0xFFFFu) != AM_OK) { all_placeholder = 0; }
    if (bus_write16(&g_m, REG_BLTSIZH, 0xFFFFu) != AM_OK) { all_placeholder = 0; }
    if (bus_write16(&g_m, REG_BLTDDAT, 0xFFFFu) != AM_OK) { all_placeholder = 0; }
    CHECK(all_placeholder
          && g_m.chipset.blt_busy == 0u && g_m.chipset.blt_con0 == 0u
          && g_m.chipset.blt_width == 0u,
          "*** $05A BLTCON0L, $05C BLTSIZV and $05E BLTSIZH are ACCEPTED AND DISCARDED "
          "- they are ECS Agnus's (F-BL12) and out of Roadmap Sec 12's scope, so the "
          "extension stays additive; $000 BLTDDAT likewise, node001C's \"dummy address\"");

    /* ---- every blitter register reads the window placeholder (C-BL10) ---- */
    all_placeholder = 1;
    for (i = 0x0040u; i <= 0x0074u; i += 2u) {
        if (i > 0x0058u && i < 0x0060u) { continue; }
        if (i > 0x0066u && i < 0x0070u) { continue; }
        if (bus_read16(&g_m, 0x00DFF000u + i) != 0x0000u) { all_placeholder = 0; }
    }
    CHECK(all_placeholder,
          "every blitter register READS $0000, the window's placeholder - all twenty "
          "are W in node0060's direction column, and C-BL10 leaves the read-back answer "
          "to the placeholder's own owner (the display milestone), not to this release");
    CHECK(bus_read16(&g_m, REG_BLTDDAT) == 0x0000u,
          "BLTDDAT $000 too, and for a SOURCED reason rather than a scope one: "
          "node001C says it \"cannot be read by the micro\", so CC-27 is not joined");
}

/* ================================================================== *
 * GROUP 2 - Table 6-2, all sixteen USE codes (ADR-0036 D5; D11.2)
 * ================================================================== */

/*
 * node0127's Table 6-2 for a THREE-WORD blit, TRANSCRIBED VERBATIM -
 * every "-" of the printed chart kept, in the printed order. This is
 * the oracle; the model's own answer is beside it, and where the two
 * differ the difference is one of ADR-0036's recorded conventions and
 * is named in the assertion.
 *
 *     USE  Active                Cycle Sequence
 *      F   A B C D    A0 B0 C0 -  A1 B1 C1 D0 A2 B2 C2 D1 D2
 *      E   A B C      A0 B0 C0 A1 B1 C1 A2 B2 C2
 *      D   A B   D    A0 B0 -  A1 B1 D0 A2 B2 D1 -  D2
 *      C   A B        A0 B0 -  A1 B1 -  A2 B2
 *      B   A   C D    A0 C0 -  A1 C1 D0 A2 C2 D1 -  D2
 *      A   A   C      A0 C0 A1 C1 A2 C2
 *      9   A     D    A0 -  A1 D0 A2 D1 -  D2
 *      8   A          A0 -  A1 -  A2
 *      7     B C D    B0 C0 -  -  B1 C1 D0 -  B2 C2 D1 -  D2
 *      6     B C      B0 C0 -  B1 C1 -  B2 C2
 *      5     B   D    B0 -  -  B1 D0 -  B2 D1 -  D2
 *      4     B        B0 -  -  B1 -  -  B2
 *      3       C D    C0 -  -  C1 D0 -  C2 D1 -  D2
 *      2       C      C0 -  C1 -  C2
 *      1         D    D0 -  D1 -  D2
 *      0    none      -  -  -  -
 */
static const char *k_printed[16] = {
    /* 0 */ "----",
    /* 1 */ "D-D-D",
    /* 2 */ "C-C-C",
    /* 3 */ "C--CD-CD-D",
    /* 4 */ "B--B--B",
    /* 5 */ "B--BD-BD-D",
    /* 6 */ "BC-BC-BC",
    /* 7 */ "BC--BCD-BCD-D",
    /* 8 */ "A-A-A",
    /* 9 */ "A-ADAD-D",
    /* A */ "ACACAC",
    /* B */ "AC-ACDACD-D",
    /* C */ "AB-AB-AB",
    /* D */ "AB-ABDABD-D",
    /* E */ "ABCABCABC",
    /* F */ "ABC-ABCDABCDD"
};

/*
 * THE MODEL'S OWN SEQUENCES, derived HERE from ADR-0036 D5's template
 * (N = 2 + [B in U] + [C in U and D in U], the D-slot writing the
 * previous word's result unless no source channel is enabled) and from
 * C-BL19's "N slots for every word, the last included" and C-BL11's
 * immediate one-slot flush. This is a SECOND derivation, written from
 * the ADR's text and not read out of the engine.
 */
static const char *k_model[16] = {
    /* 0 */ "------",
    /* 1 */ "D-D-D-",
    /* 2 */ "C-C-C-",
    /* 3 */ "C--CD-CD-D",
    /* 4 */ "B--B--B--",
    /* 5 */ "B--BD-BD-D",
    /* 6 */ "BC-BC-BC-",
    /* 7 */ "BC--BCD-BCD-D",
    /* 8 */ "A-A-A-",
    /* 9 */ "A-ADADD",
    /* A */ "ACACAC",
    /* B */ "AC-ACDACDD",
    /* C */ "AB-AB-AB-",
    /* D */ "AB-ABDABDD",
    /* E */ "ABCABCABC",
    /* F */ "ABC-ABCDABCDD"
};

/* node012A's own cost rule: N = 2 + [B] + [C and D] SLOTS per word (the
 * text is in TICKS - "minimum four, maximum eight" - and one slot is
 * two ticks). */
static unsigned template_n(unsigned code)
{
    unsigned b = (code >> 2) & 1u;
    unsigned c = (code >> 1) & 1u;
    unsigned d = code & 1u;

    return 2u + b + ((c != 0u && d != 0u) ? 1u : 0u);
}

static void setup_three_word_blit(am_machine_t *m, unsigned code, uint16_t rows)
{
    uint16_t con0 = (uint16_t)(((code & 8u) ? USEA : 0u)
                               | ((code & 4u) ? USEB : 0u)
                               | ((code & 2u) ? USEC : 0u)
                               | ((code & 1u) ? USED : 0u)
                               | 0x00F0u);          /* LF = $F0: D = A */

    (void)compose(m);
    park_the_copper(m);
    blitter_dma_only(m);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTBPTH, AM_CHIPSET_CUSTOM_BLTBPTL, BUF_B);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, BUF_C);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, con0);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((rows << 6) | 3u));
}

static void test_group2_table_6_2(void)
{
    static char seq[256];
    unsigned code;
    unsigned matches_printed = 0u;
    unsigned flush_late = 0u;
    unsigned tail_truncated = 0u;
    int all_model_ok = 1;
    unsigned cck;
    unsigned steps;
    unsigned n;

    printf("test_group2_table_6_2\n");

    for (code = 0u; code < 16u; code++) {
        setup_three_word_blit(&g_m, code, 1u);
        (void)run_blit(&g_m, seq, sizeof(seq), 400u);
        if (strcmp(seq, k_model[code]) != 0) {
            printf("  [FAIL] USE code %X: model gave \"%s\", ADR-0036 D5's template "
                   "gives \"%s\"\n", code, seq, k_model[code]);
            g_failures++;
            all_model_ok = 0;
        }
        if (strcmp(k_model[code], k_printed[code]) == 0) {
            matches_printed++;
        } else if (strlen(k_model[code]) + 1u == strlen(k_printed[code])) {
            flush_late++;       /* the printed row has one extra "-" before the flush */
        } else {
            tail_truncated++;   /* the printed row drops the last word's trailing idles */
        }
    }
    CHECK(all_model_ok,
          "*** all SIXTEEN USE codes produce ADR-0036 D5's template sequence exactly, "
          "colour clock by colour clock, for a three-word blit - the full last word "
          "(C-BL19) and the immediate one-slot flush (C-BL11) included");
    CHECK(matches_printed == 6u,
          "SIX of the sixteen match node0127's printed row EXACTLY - F, E, A, 7, 5 and "
          "3, the rows the ADR says match template and flush both");
    CHECK(flush_late == 3u,
          "THREE print the flush one slot late (9, B, D show \"- D\" where the model "
          "writes immediately) - the C-BL11 outliers, recorded, trigger: a hardware "
          "bus trace of a blit tail");
    CHECK(tail_truncated == 7u,
          "and SEVEN differ in the last word's tail - the six C-BL19 rows (C, 8, 6, 4, "
          "2, 1) whose printed form drops the trailing idles, plus row 0, whose printed "
          "four dashes price three words at the template's six. The manual calls the "
          "chart \"only ... an illustration\"; node012A's cost rule has no last-word "
          "exception, and THAT is what the model follows");

    /* Row F entry by entry, because it is the one the flush argument rests on. */
    setup_three_word_blit(&g_m, 0xFu, 1u);
    (void)run_blit(&g_m, seq, sizeof(seq), 400u);
    CHECK(strcmp(seq, "ABC-ABCDABCDD") == 0,
          "*** row F, entry for entry against node0127 as printed: \"A0 B0 C0 -  A1 B1 "
          "C1 D0 A2 B2 C2 D1 D2\" - thirteen slots, the fourth an IDLE because \"the "
          "first two sets of sources are fetched before the first destination is "
          "written\", and the thirteenth the flush");

    /* ---- three words x TWO rows, and the per-row shape repeats ---- */
    setup_three_word_blit(&g_m, 0xFu, 2u);
    (void)run_blit(&g_m, seq, sizeof(seq), 400u);
    CHECK(strcmp(seq, "ABC-ABCDABCDABCDABCDABCDD") == 0,
          "a three-word x TWO-row ABCD blit is 6 words x 4 slots + 1 flush = 25 slots, "
          "and the pipeline carries ACROSS the row boundary - the D-slot of the first "
          "word of row 1 writes the LAST word of row 0");

    /* ---- the cost formula (node012A), and the flush is the whole difference ---- */
    all_model_ok = 1;
    for (code = 0u; code < 16u; code++) {
        unsigned want;

        setup_three_word_blit(&g_m, code, 2u);
        cck = run_blit(&g_m, seq, sizeof(seq), 2000u);
        steps = (unsigned)strlen(seq);
        n = template_n(code);
        want = n * 3u * 2u
               + (((code & 1u) != 0u && (code & 0x0Eu) != 0u) ? 1u : 0u);
        if (steps != want) {
            printf("  [....] USE code %X: %u steps, %u expected\n", code, steps, want);
            all_model_ok = 0;
        }
        (void)cck;
    }
    CHECK(all_model_ok,
          "*** every USE code's total occupancy is node012A's own n x H x W SLOTS, plus "
          "EXACTLY ONE for the flush wherever a source channel feeds D. The formula "
          "t = n*H*W/7.16 prices no flush at all - row F itself prints 13 against the "
          "formula's 12 - so the immediate flush is the SMALLEST departure from it "
          "(C-BL11), not a match to it");

    /* ---- a large blit, the formula's own worked example's shape ---- */
    (void)compose(&g_m);
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((20u << 6) | 20u));
    {
        unsigned executed = 0u;
        unsigned refresh = 0u;
        unsigned guard = 0u;

        while (g_m.chipset.blt_busy != 0u && guard < 20000u) {
            am_slot_class_t cls = AM_SLOT_CLASS_FREE;

            (void)am_chipset_slot_class(g_m.timing.hpos, &cls);
            (void)elapse(&g_m, 1u);
            guard++;
            if (g_m.chipset.blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
                executed++;
            } else {
                refresh++;
            }
        }
        CHECK(executed == 2u * 20u * 20u + 1u,
              "*** a 20 x 20-word A+D blit occupies n*H*W = 2*20*20 = 800 slots plus the "
              "flush's ONE - node012A's formula, priced in slots, and the departure "
              "named");
        CHECK(refresh > 0u && executed + refresh == guard,
              "...and every colour clock of the span is either a step or a slot the "
              "blitter could not have: on this posture the only closed slots are the "
              "model's three REFRESH positions $01/$03/$05. (CC-24's FOURTH refresh "
              "slot is unplaced - R0414 - so this is a statement about the MODEL's "
              "grid and not about the hardware's line length: ADR-0036 D6 records that "
              "the model offers a blit one more open odd slot per line than the "
              "hardware would)");
    }
}

/* ================================================================== *
 * GROUP 3 - the AREA datapath (ADR-0036 D3)
 * ================================================================== */

/*
 * Runs a ONE-ROW blit of `words` words with the given control words and
 * A/B/C source buffers, and leaves the destination in BUF_D. Every
 * pointer is set, whether or not its channel is enabled, so that C-BL17
 * - a disabled channel's pointer never moves - is a real assertion and
 * not a vacuous one.
 */
static void area_blit(am_machine_t *m, uint16_t con0, uint16_t con1,
                      uint16_t afwm, uint16_t alwm, unsigned words, unsigned rows,
                      uint32_t apt, uint32_t bpt, uint32_t cpt, uint32_t dpt)
{
    static char seq[512];

    park_the_copper(m);
    blitter_dma_only(m);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, apt);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTBPTH, AM_CHIPSET_CUSTOM_BLTBPTL, bpt);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, cpt);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, dpt);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, afwm);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, alwm);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, con0);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, con1);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE,
               (uint16_t)(((uint16_t)rows << 6) | (uint16_t)(words & 0x3Fu)));
    (void)run_blit(m, seq, sizeof(seq), 4000u);
}

static void test_group3_area_datapath(void)
{
    printf("test_group3_area_datapath\n");

    /* ---- the minterm, on node011C's own numbering ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0xFF00u);
    put(&g_m, BUF_B, 0xF0F0u);
    put(&g_m, BUF_C, 0xCCCCu);
    area_blit(&g_m, (uint16_t)(USEA | USEB | USEC | USED | 0xCAu), 0x0000u,
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == (uint16_t)((0xFF00u & 0xF0F0u) | ((uint16_t)~0xFF00u & 0xCCCCu)),
          "LF $CA is AB + ~AC - node011F's cookie-cut, and rotatebits.asm's own $0BCA");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0xFF00u);
    put(&g_m, BUF_B, 0xF0F0u);
    put(&g_m, BUF_C, 0xCCCCu);
    area_blit(&g_m, (uint16_t)(USEA | USEB | USEC | USED | 0xFAu), 0x0000u,
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == (uint16_t)(0xFF00u | 0xCCCCu),
          "LF $FA is A + C - simpleline.asm's own $0BFA");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0xFF00u);
    put(&g_m, BUF_B, 0xF0F0u);
    put(&g_m, BUF_C, 0xCCCCu);
    area_blit(&g_m, (uint16_t)(USEA | USEB | USEC | USED | 0x4Au), 0x0000u,
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D)
          == (uint16_t)((0xFF00u & 0xF0F0u & (uint16_t)~0xCCCCu)
                        | ((uint16_t)~0xFF00u & 0xCCCCu)),
          "LF $4A is AB~C + ~AC - node001A's own line XOR form");

    /* ---- the A barrel shifter and its {old, new} window ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x00FFu);
    put(&g_m, BUF_A + 2u, 0xFF00u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u | 0x4000u), 0x0000u,
              0xFFFFu, 0xFFFFu, 2u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x000Fu && peek(&g_m, BUF_D + 2u) == 0xFFF0u,
          "ASH 4 ascending: word 0 is low16((0000:00FF) >> 4) = $000F and word 1 is "
          "low16((00FF:FF00) >> 4) = $FFF0 - the 32-bit {A old, A new} window, with "
          "zeros shifted in for the first word (node011F)");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x00FFu);
    put(&g_m, BUF_A - 2u, 0xFF00u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u | 0x4000u), DESC,
              0xFFFFu, 0xFFFFu, 2u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x0FF0u && peek(&g_m, BUF_D - 2u) == 0xF000u,
          "ASH 4 DESCENDING: the pointers walk DOWN and the shifter window reverses - "
          "word 0 is (((00FF:0000) << 4) >> 16) = $0FF0 and word 1 "
          "(((FF00:00FF) << 4) >> 16) = $F000");

    /*
     * ---- FIGURE 6-4's TWO FORMS, AND THIS IS THE RELEASE'S SHARPEST
     * CORPUS ORACLE (node011F, "About disabling" and the "alternative
     * but more subtle way"). The manual states the two setups are
     * EQUIVALENT for a two-word row: ASH 0 with AFWM $07FF / ALWM $FFF0,
     * against A preloaded $FFFF with ASH 5, AFWM $FFFF and ALWM $FE00.
     * Only ONE reading of a disabled A channel reproduces it - the
     * per-word re-derivation with masks and the old-word chain - which
     * is why ADR-0036 D3 promotes it from a convention to a FINDING.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0xFFFFu);
    area_blit(&g_m, (uint16_t)(USED | 0x00F0u), 0x0000u,
              0x07FFu, 0xFFF0u, 2u, 2u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x07FFu && peek(&g_m, BUF_D + 2u) == 0xFFF0u
          && peek(&g_m, BUF_D + 4u) == 0x07FFu && peek(&g_m, BUF_D + 6u) == 0xFFF0u,
          "Figure 6-4 form 1 - ASH 0, AFWM $07FF, ALWM $FFF0 - gives $07FF $FFF0 on "
          "every row: 11 + 12 = 23 pixels from pixel 5, which is what the text says");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x5000u);   /* ASH 5, set BEFORE the load */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0xFFFFu);
    area_blit(&g_m, (uint16_t)(0x5000u | USED | 0x00F0u), 0x0000u,
              0xFFFFu, 0xFE00u, 2u, 2u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x07FFu && peek(&g_m, BUF_D + 2u) == 0xFFF0u
          && peek(&g_m, BUF_D + 4u) == 0x07FFu && peek(&g_m, BUF_D + 6u) == 0xFFF0u,
          "*** Figure 6-4 form 2 - A preloaded $FFFF, ASH 5, AFWM $FFFF, ALWM $FE00 - "
          "produces the IDENTICAL row, on every row, exactly as node011F says the "
          "\"alternative but more subtle way\" does. A disabled A channel is therefore "
          "RE-DERIVED PER WORD, masks and old-word chain included ("
          "\"all other operations are still performed\"); a load-time value presented "
          "unchanged gives $FFFF at word 0, a zero-filled load shift gives $0600 at "
          "word 1, and a per-word shift without the old-word chain gives $07F0");

    /*
     * ---- and B is NOT re-derived: node011F's warning example, the
     * other half of the Family-B split (C-BL13's conventional residue).
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x4000u);   /* BSH 4 at the LOAD */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBDAT, 0x0001u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x2000u);   /* BSH 2 AFTERWARDS */
    area_blit(&g_m, (uint16_t)(USED | 0x00CCu), 0x2000u,
              0xFFFFu, 0xFFFFu, 2u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x1000u && peek(&g_m, BUF_D + 2u) == 0x1000u,
          "*** a DISABLED B presents the value the LOAD shifted, unchanged, on every "
          "word - ror16($0001,4) = $1000 - even though BSH is 2 by the time the blit "
          "runs. That is node011F's own worked example (\"the resulting BDATA that is "
          "used is \\\"1<<4\\\", not \\\"1<<2\\\"\"), and it is why the two channels "
          "follow DIFFERENT rules: each on its own worked example, the "
          "cross-application left as C-BL13's conventional residue");

    /* ---- a disabled channel's pointer never moves (C-BL17) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u), 0x0000u,
              0xFFFFu, 0xFFFFu, 3u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(g_m.chipset.blt_pt[1] == BUF_B && g_m.chipset.blt_pt[2] == BUF_C,
          "the B and C pointers are EXACTLY where the program left them after a blit "
          "that did not enable them - C-BL17, node011B's \"no memory cycles will be "
          "executed for that channel\"");
    CHECK(g_m.chipset.blt_pt[0] == BUF_A + 6u && g_m.chipset.blt_pt[3] == BUF_D + 6u,
          "...while A and D advanced by two per word - and node0020's continuation "
          "sentence holds: after the blit the D pointer \"will contain the last data "
          "address (plus increment and modulo)\"");

    /* ---- the modulo, signed and with bit 0 ignored (F-BL5) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAMOD, 0xFFFFu);   /* -1 -> bit 0 ignored -> -2 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTDMOD, 0x0004u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u), 0x0000u,
              0xFFFFu, 0xFFFFu, 2u, 2u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(g_m.chipset.blt_pt[0] == BUF_A + 2u * 4u - 2u * 2u,
          "BLTAMOD $FFFF is -2, not -1: \"The least significant bit of all pointers and "
          "modulos is ignored\" (node012D), and the clear happens BEFORE the sign "
          "extension");
    CHECK(g_m.chipset.blt_pt[3] == BUF_D + 2u * 4u + 2u * 4u,
          "...and BLTDMOD $0004 is added once per ROW, at the last word (F-BL5)");

    /* ---- zero detect, on the fill output, even with D disabled ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x0000u);
    area_blit(&g_m, (uint16_t)(USEA | 0x00F0u), 0x0000u,
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(g_m.chipset.blt_zero == 1u,
          "BZERO survives an all-zero result with the D channel DISABLED - node0126's "
          "\"even if those destination bits are not written due to the D DMA channel "
          "being disabled\"");
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x0001u);
    area_blit(&g_m, (uint16_t)(USEA | 0x00F0u), 0x0000u,
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(g_m.chipset.blt_zero == 0u,
          "...and one non-zero destination word clears it, D channel or no D channel");
}

/* ================================================================== *
 * GROUP 4 - area fill (ADR-0036 D3 step 6; D11.3)
 * ================================================================== */
static void fill_word(am_machine_t *m, uint16_t pattern, uint16_t con1_fill)
{
    (void)compose(m);
    park_the_copper(m);
    blitter_dma_only(m);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, 0x0000u);      /* ASH 0 at the load */
    chip_write(m, AM_CHIPSET_CUSTOM_BLTADAT, pattern);
    /* A is DISABLED and re-derived per word from the constant (D3 step
     * 0's finding), D is the only channel: the blit is the manual's own
     * "any other blit" with fill riding on it. */
    area_blit(m, (uint16_t)(USED | 0x00F0u), (uint16_t)(con1_fill | DESC),
              0xFFFFu, 0xFFFFu, 1u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
}

static void test_group4_area_fill(void)
{
    printf("test_group4_area_fill\n");

    /*
     * node0122's FOUR WORKED WORDS, verbatim. The input pattern is the
     * manual's own "00100100-00011000" = $2418, and the four outputs
     * are the four the text prints for IFE/EFE crossed with FCI = 0/1.
     * These four are the ONLY definition of the mechanism the corpus
     * gives, so reproducing them bit-exactly is the whole of the
     * assertion - the loop was DERIVED from them, not the other way
     * round.
     */
    fill_word(&g_m, 0x2418u, IFE);
    CHECK(peek(&g_m, BUF_D) == 0x3C18u,
          "*** node0122 word 1: 00100100-00011000 with INCLUSIVE fill and FCI = 0 "
          "yields 00111100-00011000 ($3C18), bit for bit");
    fill_word(&g_m, 0x2418u, EFE);
    CHECK(peek(&g_m, BUF_D) == 0x1C08u,
          "*** node0122 word 2: the same pattern with EXCLUSIVE fill yields "
          "00011100-00001000 ($1C08) - \"one pixel narrower\", as the text says");
    fill_word(&g_m, 0x2418u, (uint16_t)(IFE | FCI));
    CHECK(peek(&g_m, BUF_D) == 0xE7FFu,
          "*** node0122 word 3: inclusive fill with the FCI bit set yields "
          "11100111-11111111 ($E7FF) - the area \"outside\" the lines filled");
    fill_word(&g_m, 0x2418u, (uint16_t)(EFE | FCI));
    CHECK(peek(&g_m, BUF_D) == 0xE3F7u,
          "*** node0122 word 4: exclusive fill with FCI set yields "
          "11100011-11110111 ($E3F7). All four of the manual's worked words, and FCI "
          "is BIT 2 - node001A's register map prints FCI 02 / IFE 03 / EFE 04, and it "
          "is ruled over node0122's own prose calling FCI \"bit 3\" (family B-ii)");

    /* Both bits set: IFE wins (C-BL15), because the inclusive form is
     * the exclusive form OR-ed with the carry - the superset, and the
     * reading that invents the least over a corpus silence. */
    fill_word(&g_m, 0x2418u, (uint16_t)(IFE | EFE));
    CHECK(peek(&g_m, BUF_D) == 0x3C18u,
          "with BOTH IFE and EFE set the INCLUSIVE rule applies - convention C-BL15, "
          "over a corpus that defines neither the combination nor a priority; trigger, "
          "a source defining either");

    /* ---- the carry chain across the words of a row ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x0001u);
    put(&g_m, BUF_A + 2u, 0x8000u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u), IFE,
              0xFFFFu, 0xFFFFu, 2u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0xFFFFu && peek(&g_m, BUF_D + 2u) == 0xFFFFu,
          "*** the fill carry CROSSES A WORD BOUNDARY: a row whose only set bits are "
          "bit 0 of the first word and bit 15 of the second fills solid, both words. "
          "The chain runs from bit 0 upward within a word and word to word in FETCH "
          "order, which is why node012D says fill \"only works correctly in descending "
          "mode\" - the model REPRODUCES that rather than papering over it (C-BL15)");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x0003u);
    put(&g_m, BUF_A + 2u, 0x0000u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u), IFE,
              0xFFFFu, 0xFFFFu, 2u, 1u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0x0003u && peek(&g_m, BUF_D + 2u) == 0x0000u,
          "...and a pair of adjacent set bits closes the region inside the first word, "
          "so the carry leaves the row at 0 and the second word is untouched");

    /* The carry is RELOADED from FCI at word 0 of every row (node0122's
     * "starting fill state beginning at the rightmost edge of each
     * line"), not carried across the row boundary. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, BUF_A, 0x0001u);
    put(&g_m, BUF_A + 2u, 0x0001u);
    area_blit(&g_m, (uint16_t)(USEA | USED | 0x00F0u), IFE,
              0xFFFFu, 0xFFFFu, 1u, 2u, BUF_A, BUF_B, BUF_C, BUF_D);
    CHECK(peek(&g_m, BUF_D) == 0xFFFFu && peek(&g_m, BUF_D + 2u) == 0xFFFFu,
          "the carry is RELOADED FROM FCI at word 0 of EVERY row - node0122's "
          "\"the starting fill state beginning at the rightmost edge of each line\" - "
          "so a one-word row's own bit 0 fills its own row and neither row inherits "
          "the other's carry");
}

/* ================================================================== *
 * GROUP 5 - status, interrupts and the Copper's BFD (ADR-0036 D8; D11.4)
 * ================================================================== */
static void list_put(am_machine_t *m, uint32_t base, unsigned i,
                     uint16_t ir1, uint16_t ir2)
{
    put(m, base + 4u * i, ir1);
    put(m, base + 4u * i + 2u, ir2);
}

static void arm_copper(am_machine_t *m, uint32_t base)
{
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((base >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(base & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

/* A D-only blit of `words` x `rows`, started through the CHIPSET path so
 * that it costs no machine time. Its result is uninteresting; its
 * DURATION is what the status assertions need. */
static void start_plain_blit(am_machine_t *m, unsigned words, unsigned rows)
{
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE,
               (uint16_t)(((uint16_t)rows << 6) | (uint16_t)words));
}

static void test_group5_status(void)
{
    static char seq[512];
    unsigned i;
    unsigned guard;
    uint8_t level;

    printf("test_group5_status\n");

    /* ---- BBUSY is set IN THE WRITE'S OWN COLOUR CLOCK (the probe) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    /* A LONG blit on purpose: the three reads below go through the
     * historically faithful ARBITRATED path, so each of them COSTS
     * colour clocks and contends with the blit it is probing. A short
     * blit would finish between the probes and the idiom would be
     * asserted against an already-clear BBUSY - which is a test bug,
     * not a model one, and is recorded as such in the Gate 3 notes. */
    start_plain_blit(&g_m, 64u, 16u);
    CHECK(g_m.chipset.blt_busy == 1u,
          "*** BBUSY is 1 in the BLTSIZE write's OWN colour clock - the A500 is a Fat "
          "Agnus 8370/8371 (node0005) and node0123's Fat Agnus statement is the one "
          "that applies. This white-box read of the scalar is the PROBE of the set "
          "instant; the btst idiom below is a compatibility check, not a probe");
    CHECK((bus_read16(&g_m, REG_DMACONR) & 0x4000u) != 0u,
          "...and DMACONR bit 14 reads it back, composed at READ time from the blitter's "
          "scalar - interpretation I-7 retires, and AM_CHIPSET_DMACON_MASK is unchanged "
          "because BBUSY is not storage");
    CHECK((bus_read8(&g_m, REG_DMACONR) & 0x40u) != 0u,
          "...through the BYTE lane too: `btst.b #DMAB_BLTDONE-8,DMACONR(a1)` reads the "
          "EVEN byte of $DFF002, whose bit 6 is word bit 14 - which is the access all "
          "three chapter-6 listings actually make");
    CHECK((bus_read8(&g_m, REG_DMACONR) & 0x40u) != 0u,
          "node0123's DOUBLE-btst idiom passes: \"The first 'test' of the blitter done "
          "bit may not return the correct result, but the second will\" is written for "
          "the OLDER Agnus, so on Fat Agnus the two reads agree and the idiom "
          "discriminates nothing - a COMPATIBILITY check (attempt-1 condition c5)");

    /* ---- and cleared in the END-INSTANT colour clock ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    start_plain_blit(&g_m, 4u, 1u);
    (void)run_blit(&g_m, seq, sizeof(seq), 200u);
    CHECK(strcmp(seq, "D-D-D-D-") == 0 && g_m.chipset.blt_busy == 0u,
          "*** BBUSY clears in the colour clock the LAST STEP executes in - a four-word "
          "D-only blit is eight slots (C-BL19's full last word), and the eighth is "
          "where BBUSY goes to 0. The six printed rows that truncate the last word's "
          "tail would put it up to two colour clocks earlier; that departure is named, "
          "not hidden");
    CHECK((bus_read16(&g_m, REG_DMACONR) & 0x4000u) == 0u,
          "...and DMACONR agrees");

    /* ---- BZERO both ways ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x0000u);
    start_plain_blit(&g_m, 2u, 1u);
    (void)run_blit(&g_m, seq, sizeof(seq), 200u);
    CHECK(g_m.chipset.blt_zero == 1u && (bus_read16(&g_m, REG_DMACONR) & 0x2000u) != 0u,
          "BZERO survives an all-zero blit and DMACONR bit 13 reads it");
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x0001u);
    start_plain_blit(&g_m, 2u, 1u);
    (void)run_blit(&g_m, seq, sizeof(seq), 200u);
    CHECK(g_m.chipset.blt_zero == 0u && (bus_read16(&g_m, REG_DMACONR) & 0x2000u) == 0u,
          "...and one non-zero destination word clears it. The manual says the bit \"is "
          "only valid after the blitter has completed\" (node0126); the model's "
          "in-progress value is the running result, a deterministic rendering of a read "
          "the source itself calls invalid");

    /* ---- THE BLIT INTERRUPT, latched AND PRESENTED in the end instant ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_BLIT));
    start_plain_blit(&g_m, 2u, 1u);
    guard = 0u;
    while (g_m.chipset.blt_busy != 0u && guard < 200u) {
        (void)elapse(&g_m, 1u);
        guard++;
    }
    level = 0u;
    (void)am_chipset_ipl(&g_m.chipset, &level);
    CHECK((g_m.chipset.intreq & INT_BLIT) != 0u,
          "INTREQ bit 6 BLIT is latched in the blit's end-instant colour clock "
          "(node0036, \"Blitter finished\")");
    CHECK(level == 3u,
          "*** ...and am_chipset_ipl PRESENTS LEVEL 3 IN THAT SAME COLOUR CLOCK. This "
          "is the B1 assertion: blt_tick must run LAST (D6) and the interrupt must be "
          "presented at once (D8), so the in-tick derivation block MOVED to the tail of "
          "am_chipset_tick. A third derivation point inside blt_tick would have amended "
          "ADR-0023 D3's \"exactly one in-tick call\"; a defined delay would have made "
          "this assertion unprovable");
    CHECK((bus_read16(&g_m, REG_INTREQR) & INT_BLIT) != 0u,
          "...and a program reading INTREQR sees it");
    CHECK(bus_write16(&g_m, REG_INTREQ, INT_BLIT) == AM_OK
          && (g_m.chipset.intreq & INT_BLIT) == 0u,
          "...cleared only by the program's own INTREQ write (F-II1's latch)");

    /* ---- START INSTANT, the CPU path: the NEXT colour clock (C-BL18) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
    if (drive_to_hpos(&g_m, 0x0040u)) {
        CHECK(bus_write16(&g_m, REG_BLTSIZE, (uint16_t)((1u << 6) | 1u)) == AM_OK,
              "a CPU write to $DFF058 through the historically faithful path starts a blit");
        CHECK(g_m.chipset.blt_busy == 1u
              && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE,
              "*** the blit is BUSY but has taken NO STEP in the write's own colour "
              "clock: the timed access asks the bus, the colour clock is ticked - and "
              "its blt_tick has already run - and only then does the store land "
              "(C-BL18, the CPU half)");
        (void)elapse(&g_m, 1u);
        CHECK(g_m.chipset.blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_NONE,
              "...and the FIRST step is in the very NEXT colour clock");
    } else {
        CHECK(0, "the machine reached hpos $40");
    }

    /* ---- START INSTANT, the Copper path: the SAME colour clock ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COPCON, 0x0002u);    /* CDANG - $40-$7E */
    list_put(&g_m, COPPER_LIST, 0u, (uint16_t)OFF_BLTSIZE, (uint16_t)((1u << 6) | 1u));
    list_put(&g_m, COPPER_LIST, 1u, 0xFFFFu, 0xFFFEu);
    arm_copper(&g_m, COPPER_LIST);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_COPEN));
    guard = 0u;
    while (g_m.chipset.blt_busy == 0u && guard < 400u) {
        (void)elapse(&g_m, 1u);
        guard++;
    }
    CHECK(g_m.chipset.blt_busy == 1u && guard < 400u,
          "a Copper MOVE to BLTSIZE starts a blit (CDANG is what lets a list reach "
          "$40-$7E at all - node0052, and cop_move_allowed already enforced it)");
    CHECK(g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE
          && g_m.chipset.cop_claimed != 0u,
          "*** OPEN ITEM FOR GATE 4 - C-BL18's Copper half is UNREACHABLE as written. "
          "ADR-0036 D5 says a Copper-started blit \"takes its first step in the "
          "write's own CCK\"; D6 rule 3 says the blitter may not take a slot the "
          "Copper claimed. Both cannot hold, because cop_execute only ever runs on a "
          "colour clock in which cop_tick has ALREADY claimed the slot for its own IR2 "
          "fetch. The model follows D6 - the reading that invents nothing - so the "
          "blit is LIVE in the MOVE's own colour clock (blt_tick runs, BBUSY is "
          "readable, the monitor ticks) and its first STEP is the next open slot. "
          "Recorded in the Gate 3 notes; the ADR sentence needs a Gate 4 amendment");
    {
        unsigned delta = 0u;

        while (g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE
               && delta < 8u) {
            (void)elapse(&g_m, 1u);
            delta++;
        }
        CHECK(delta >= 1u && delta <= 4u,
              "...and the first step follows within a few colour clocks - not always "
              "the very next one, because the slots immediately after a Copper MOVE are "
              "whatever the grid and the list leave: on this run the MOVE lands at "
              "hpos $04, hpos $05 is one of the model's three REFRESH positions and "
              "hpos $06 is the Copper's next fetch. The OBSERVABLE difference between "
              "the two writer paths is therefore not the first step's instant but "
              "WHETHER blt_tick sees the blit at all in the write's own colour clock: "
              "on the Copper path it does, on the CPU path it does not");
    }

    /* ---- the Copper's WAIT and the blitter-finished gate (C-BL7) ---- */
    for (i = 0u; i < 2u; i++) {
        uint16_t bfd = (uint16_t)((i != 0u) ? 0x8000u : 0x0000u);

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, COPPER_LIST, 0u, 0x0001u, (uint16_t)(bfd | 0x7FFEu));
        list_put(&g_m, COPPER_LIST, 1u, 0x0108u /* BPL1MOD */, 0x0BEEu);
        list_put(&g_m, COPPER_LIST, 2u, 0xFFFFu, 0xFFFEu);
        arm_copper(&g_m, COPPER_LIST);
        set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_COPEN));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((16u << 6) | 8u));
        (void)elapse(&g_m, 20u);
        if (bfd == 0u) {
            CHECK(g_m.chipset.blt_busy != 0u && g_m.chipset.bpl1mod == 0,
                  "*** a Copper WAIT with BFD = 0 is HELD by a running blit even though "
                  "its beam comparison is satisfied - the blitter-finished gate, whose "
                  "\"no effect this release\" note ADR-0027 left for exactly now");
            guard = 0u;
            while (g_m.chipset.blt_busy != 0u && guard < 4000u) {
                (void)elapse(&g_m, 1u);
                guard++;
            }
            CHECK(g_m.chipset.bpl1mod == 0,
                  "...still held in the colour clock the blit ENDS in: cop_tick runs "
                  "BEFORE blt_tick, so the Copper reads blt_busy as of this clock and "
                  "cannot see the clear yet");
            (void)elapse(&g_m, 24u);
            CHECK(g_m.chipset.bpl1mod == (int16_t)0x0BEE,
                  "...and released in the colour clocks that follow - a ONE-COLOUR-CLOCK "
                  "ordering consequence of D6's engine order, recorded rather than tuned");
        } else {
            CHECK(g_m.chipset.blt_busy != 0u
                  && g_m.chipset.bpl1mod == (int16_t)0x0BEE,
                  "*** the SAME WAIT with BFD = 1 is NOT held: the list runs straight "
                  "through while the blit is still in progress (node005A: bit 15 is "
                  "\"not part of the beam counter comparison mask\")");
        }
    }

    /* ---- and the SKIP, by the SAME rule (C-BL7's one-rule reading) ---- */
    for (i = 0u; i < 2u; i++) {
        uint16_t bfd = (uint16_t)((i != 0u) ? 0x8000u : 0x0000u);

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        list_put(&g_m, COPPER_LIST, 0u, 0x0001u, (uint16_t)(bfd | 0x7FFEu | 1u));
        list_put(&g_m, COPPER_LIST, 1u, 0x0108u /* BPL1MOD */, 0x0111u);
        list_put(&g_m, COPPER_LIST, 2u, 0x010Au /* BPL2MOD */, 0x0222u);
        list_put(&g_m, COPPER_LIST, 3u, 0xFFFFu, 0xFFFEu);
        arm_copper(&g_m, COPPER_LIST);
        set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_COPEN));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((16u << 6) | 8u));
        (void)elapse(&g_m, 24u);
        if (bfd == 0u) {
            CHECK(g_m.chipset.blt_busy != 0u
                  && g_m.chipset.bpl1mod == (int16_t)0x0111,
                  "*** a Copper SKIP with BFD = 0 does NOT skip while a blit runs - the "
                  "instruction after it EXECUTES. node0059 names bit 15 \"The "
                  "blitter-finished-disable bit\" for the SKIP word and cross-references "
                  "node005D's definition rather than giving a second one, so C-BL7 is "
                  "ONE RULE for WAIT and SKIP alike");
        } else {
            CHECK(g_m.chipset.blt_busy != 0u
                  && g_m.chipset.bpl1mod == 0 && g_m.chipset.bpl2mod == (int16_t)0x0222,
                  "...and with BFD = 1 the same SKIP skips: the first MOVE never runs, "
                  "the second does");
        }
    }

    /* ---- the BLTEN/DMAEN gate PAUSES rather than aborts (C-BL12) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    start_plain_blit(&g_m, 8u, 1u);
    (void)elapse(&g_m, 4u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_BLTEN);   /* clear BLTEN */
    {
        uint16_t word_at_pause = g_m.chipset.blt_word;

        (void)elapse(&g_m, 50u);
        CHECK(g_m.chipset.blt_busy == 1u && g_m.chipset.blt_word == word_at_pause
              && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE,
              "*** clearing BLTEN mid-blit PAUSES it: BBUSY stays set, the position "
              "holds and no slot is claimed (C-BL12 - pausing is the rendering under "
              "which enabling and disabling are inverses, which is the least state)");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_BLTEN));
        (void)run_blit(&g_m, seq, sizeof(seq), 200u);
        CHECK(g_m.chipset.blt_busy == 0u,
              "...and setting it again RESUMES the blit where it stopped, to completion");
    }

    /* ---- a BLTSIZE write while BBUSY restarts (C-BL6) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    blitter_dma_only(&g_m);
    start_plain_blit(&g_m, 8u, 1u);
    (void)elapse(&g_m, 6u);
    CHECK(g_m.chipset.blt_word != 0u, "the blit is under way");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 2u));
    CHECK(g_m.chipset.blt_busy == 1u && g_m.chipset.blt_word == 0u
          && g_m.chipset.blt_width == 2u && g_m.chipset.blt_height == 1u
          && g_m.chipset.blt_d_pending == 0u,
          "a BLTSIZE write while BBUSY = 1 RESTARTS the blit with the new size and a "
          "fresh pipeline - the same path a fresh start runs (C-BL6, over node0124's "
          "\"none of the blitter registers should be written\" and node005D's "
          "\"unpredictable results\": a deterministic rendering is required and this is "
          "the one with no hidden state)");
}

/* ================================================================== *
 * GROUP 6 - contention and blitter nasty (ADR-0036 D6/D7; D11.5)
 * ================================================================== */
static void test_group6_contention(void)
{
    static am_bus_trace_record_t rec[16];
    am_bus_trace_t tr;
    uint16_t probe = 0u;
    uint64_t before;
    uint64_t spent;
    unsigned i;

    printf("test_group6_contention\n");

    /*
     * ---- (a) BLTPRI = 1: the blitter keeps EVERY available cycle.
     *
     * The arithmetic is exact and is why this blit is seven slots. A
     * three-word A+D blit is N = 2 slots per word plus the flush: seven.
     * Started by a chipset write at the ODD clock $3F, it occupies
     * $40..$46. Standing on $40 the CPU is refused at $40, $42, $44 and
     * $46 (four thefts) and waits the odd clocks between (four
     * mis-phases), and is granted at $48, the first even slot after the
     * blit ends.
     *
     * [R0549 / ADR-0036 Amendment A3 (decisions of Francesco 2026-11-01):
     * re-derived. $41 is word 0's D slot with nothing pending - it moves
     * no word and no longer CLAIMS (D5-A3.1), so a CPU standing on $40 is
     * granted $41 (releases/R0549_Blitter_Idle_Correction/tests/host,
     * T-IDLE1). The CPU now stands on $42, word 1's A: from there every
     * slot moves a word (A1 $42, D0 $43, A2 $44, D1 $45, flush $46), so
     * "the blit's whole remaining span" still means what it meant -
     * refused $42..$46, granted $47, five colour clocks.]
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_BLTPRI));
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    if (drive_to_hpos(&g_m, 0x003Fu)) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 3u));
        CHECK(am_bus_trace_attach(&g_m.bus, &tr, rec, 16u) == AM_OK, "a trace attaches");
        (void)elapse(&g_m, 3u);         /* stand on $42, word 1's A (R0549 / A3: was $40) */
        before = g_m.timing.cck;
        CHECK(am_memory_read16(&g_m.memory, BUF_C, &probe) == AM_OK,
              "an ARBITRATED CPU access is issued into a running blit");
        spent = g_m.timing.cck - before;
        CHECK(spent == 5u && g_m.chipset.blt_busy == 0u,
              "*** BLTPRI = 1: the 68000 is denied for the blit's WHOLE remaining span "
              "of moving words and granted the moment it ends - 5 colour clocks, $42-$46 "
              "(R0506: the odd clock after them is open and taken at once). "
              "node002F, verbatim: BLTPRI is \"preventing micro from stealing any bus "
              "cycles while blitter DMA is running\" [R0549 / ADR-0036 A3: re-derived "
              "from $42; the cycles meant are the ones the blitter uses, D1 (a)]");
        CHECK(tr.count == 1u && rec[0].steal_wait == 5u && rec[0].waits == 0u,
              "...and the trace records five thefts and no mis-phase - every slot from $42 "
              "moves a word and is held [R0549 / A3: was seven, idle included, under the "
              "old C-BL1]. `steal_wait` was widened BY "
              "DEFINITION at ADR-0027 to \"any Agnus DMA claimant\", which was written "
              "for this - the record is still 24 bytes and per-thief attribution stays "
              "deferred (ADR-0036 D9)");
        (void)am_bus_trace_detach(&g_m.bus);
    } else {
        CHECK(0, "the machine reached hpos $3F");
    }

    /*
     * ---- (b) BLTPRI = 0: three unsatisfied memory cycles, then ONE
     *          released cycle (ADR-0036 A2, R0496).
     *
     * The same blit, the same standing clock. node012B's unit is the
     * colour clock ("A memory cycle is approximately 280 ns"), so the
     * refused $40, the waited $41 and the refused $42 are the three; the
     * monitor consumes each flag in the next clock, the count reaches 3
     * at $43 and the blitter releases $43 - an ODD slot, the next open
     * one - which the 68000 takes. Three colour clocks, and the blit's
     * fourth slot slips to $44. (Before A2 the count ran over CPU-eligible
     * clocks only and the grant came at $46, six clocks in - twice the
     * source's count; R0495 traced the demo's audio gaps to it.)
     *
     * [R0549 / ADR-0036 A3: re-derived two clocks later for (a)'s reason -
     * $41 now leaves the bus open (T-IDLE0). Standing on $42: refused $42,
     * waited $43 (D0, a moving word), refused $44, released $45 - the
     * same three colour clocks, at word 1.]
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN));   /* BLTPRI = 0 */
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    if (drive_to_hpos(&g_m, 0x003Fu)) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 3u));
        CHECK(am_bus_trace_attach(&g_m.bus, &tr, rec, 16u) == AM_OK, "a trace attaches");
        (void)elapse(&g_m, 3u);         /* stand on $42 (R0549 / A3: was $40) */
        before = g_m.timing.cck;
        CHECK(am_memory_read16(&g_m.memory, BUF_C, &probe) == AM_OK,
              "the same access into the same blit, with BLTPRI = 0");
        spent = g_m.timing.cck - before;
        CHECK(spent == 3u,
              "*** BLTPRI = 0: the 68000 is unsatisfied for THREE COLOUR CLOCKS - "
              "refused at $42, waiting at $43, refused at $44 - and granted the "
              "released $45, three colour clocks [R0549 / A3: re-derived from $42]. node012B: \"A memory cycle is "
              "approximately 280 ns\"; \"If the 68000 is unsatisfied for three "
              "consecutive memory cycles, the blitter will release the bus for one "
              "cycle\" (ADR-0036 A2)");
        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
              "...three thefts (R0549 / A3: $43 is D0, a moving word, held) and the blit is NOT over - the "
              "released cycle costs it exactly one colour clock (C-BL2 as rewritten "
              "by A2)");
        CHECK(g_m.chipset.blt_busy != 0u,
              "...the blit is still running when the CPU gets its slot, which is the "
              "whole difference from the BLTPRI = 1 case above");
        (void)am_bus_trace_detach(&g_m.bus);
    } else {
        CHECK(0, "the machine reached hpos $3F");
    }

    /*
     * ---- (c) an ODD slot taken by a SPRITE fetch delays the blit.
     *
     * This is `dma_slot_taken`'s only observable, and it is the whole of
     * ADR-0028 D4 / C-15's discharge: the sprite channels still have no
     * request scalar, and their slot use reaches the arbiter ONLY
     * through this scalar, ONLY when a blit is competing.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    put(&g_m, SPR_DATA, 0x2A00u);       /* a control pair for sprite 0 */
    put(&g_m, SPR_DATA + 2u, 0x2B00u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0PTH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0PTL, (uint16_t)(SPR_DATA & 0xFFFEu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_SPREN));
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    /* [R0557 / ADR-0028 A1: the sprite channels fetch nothing before the control line (25 PAL), and its sixteen
     * slots are taken only from there. Was: "Line 1 or later: line 0 fetches nothing (CC-21 clause 2)", waiting
     * while vpos == 0.] */
    while (g_m.timing.vpos < 25u) {
        (void)elapse(&g_m, 1u);
    }
    if (drive_to_hpos(&g_m, 0x0010u)) {
        unsigned denied_at_15 = 0u;
        unsigned denied_at_17 = 0u;
        uint32_t spr_pt_before = g_m.chipset.spr_pt[0];

        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 16u));
        for (i = 0u; i < 24u; i++) {
            (void)elapse(&g_m, 1u);
            if (g_m.timing.hpos == 0x0015u
                    && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
                denied_at_15++;
            }
            if (g_m.timing.hpos == 0x0017u
                    && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
                denied_at_17++;
            }
        }
        CHECK(denied_at_15 == 1u && denied_at_17 == 1u,
              "*** an odd slot in which a SPRITE actually transfers is NOT open: the "
              "blitter executes nothing at $15 and $17 and the blit is delayed one "
              "colour clock each time. That is node012B's rule read the right way round "
              "- \"If a device does not request one of its allocated time slots, the "
              "slot is open for other uses\", so a slot it DOES use is not");
        CHECK(g_m.chipset.spr_pt[0] == spr_pt_before + 4u,
              "...and the sprite channel is UNTOUCHED by the blitter's presence: both "
              "control words fetched, the pointer advanced twice. The traffic runs one "
              "way, which is what ADR-0028 D4 deferred to this release and what C-15 "
              "requires");
        CHECK(g_m.chipset.spr_pos[0] == 0x2A00u && g_m.chipset.spr_ctl[0] == 0x2B00u,
              "...and the words really are the ones the channel fetched");
    } else {
        CHECK(0, "the machine reached hpos $10");
    }

    /*
     * ---- (d) DISPLAY DMA outranks the blitter, and the blit is longer
     * by EXACTLY the bitplane engine's claimed count.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(4u << 12));   /* BPU = 4, lores */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0xF4C1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    for (i = 0u; i < 6u; i++) {
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + 2u * i), 0x0000u);
        chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + 2u * i), 0x5000u);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_BPLEN));
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00F0u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    /* Inside the vertical display window - DIWSTRT $2C81 opens it at
     * line 44 - because a blit that runs entirely in vertical blank
     * meets no bitplane cell at all and would assert nothing. */
    while (g_m.timing.vpos < 50u) {
        (void)elapse(&g_m, 1u);
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((8u << 6) | 16u));
    {
        unsigned total = 0u;
        unsigned steps = 0u;
        unsigned bpl_denials = 0u;
        unsigned other_denials = 0u;

        while (g_m.chipset.blt_busy != 0u && total < 40000u) {
            (void)elapse(&g_m, 1u);
            total++;
            if (g_m.chipset.blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
                steps++;
            } else if (g_m.chipset.bpl_claimed != 0u) {
                bpl_denials++;
            } else {
                other_denials++;
            }
        }
        CHECK(steps == 2u * 8u * 16u,
              "an 8-word x 16-row D-only blit is still exactly n*H*W = 256 slots' worth "
              "of work with display DMA running - contention changes WHEN, never HOW "
              "MUCH");
        CHECK(bpl_denials > 0u && total == steps + bpl_denials + other_denials,
              "*** ...and the blit's span is longer by EXACTLY the bitplane engine's "
              "claimed count plus the refresh slots - every colour clock of the span is "
              "either a step or a slot the blitter demonstrably could not have. "
              "Display DMA outranks the blitter (node012B), and the blitter reads "
              "`bpl_claimed` rather than recomputing the fetch window, which is why "
              "blt_tick must run after bpl_tick");
    }
}

/* ================================================================== *
 * GROUP 7 - the three chapter-6 listings, RUN AS PROGRAMS (D11.1)
 * ================================================================== *
 *
 * THE STRONGEST ORACLE IN THE RELEASE, and the reason is simply that
 * nothing in these three programs was authored here: Commodore wrote
 * them, the manual prints them, and they run on real hardware. They are
 * reproduced from the corpus VERBATIM - node02DE, node02DF, node02E0 -
 * and assembled to the machine words below.
 *
 * HOW THE WORDS BELOW WERE PRODUCED, stated because Manifest Sec 7.2
 * forbids an unexplained constant: each listing was assembled from the
 * corpus text with m68k-linux-gnu-as and the resulting .text section
 * emitted as these arrays. THE ASSEMBLER IS A DEVELOPMENT AID AND NOT A
 * TEST DEPENDENCY - `verify` must run on a clean checkout with no m68k
 * cross toolchain, which is exactly why am68k_vectors and the DiagROM
 * targets sit outside it - so the words are committed and the source is
 * in the comments beside them.
 *
 * WHAT HAD TO BE SUPPLIED, and it is one thing: the listings `include
 * 'hardware/blit.i'` and use its symbols. THAT FILE IS NOT IN THE
 * AUTHORIZED TECHNICAL GROUND TRUTH (Manifest Sec 4.3.1 admits the
 * hardware manual, the ROM Kernel manuals and the MC68000 manual - not
 * the AmigaOS include tree), so its values are NOT transcribed from
 * memory. The register offsets come from node0060's own address table;
 * DEST is BLTCON0 bit 8 (USED) from node001A's map; LINEMODE and
 * SIGNFLAG are BLTCON1 bits 0 and 6 from the same map; and the eight
 * OCTANTn constants are DERIVED from ADR-0036 D4's octant rule
 * (SUD = 1 iff the major axis is horizontal, AUL = 1 iff the major step
 * is negative, SUL = 1 iff the minor step is negative) applied to
 * simpleline.asm's OWN classification of each dx/dy sign case:
 *
 *     OCTANT1 $10  major right, minor down    SUD=1 AUL=0 SUL=0
 *     OCTANT2 $00  major down,  minor right   SUD=0 AUL=0 SUL=0
 *     OCTANT3 $08  major down,  minor left    SUD=0 AUL=0 SUL=1
 *     OCTANT4 $14  major left,  minor down    SUD=1 AUL=1 SUL=0
 *     OCTANT5 $1C  major left,  minor up      SUD=1 AUL=1 SUL=1
 *     OCTANT6 $0C  major up,    minor left    SUD=0 AUL=1 SUL=1
 *     OCTANT7 $04  major up,    minor right   SUD=0 AUL=1 SUL=0
 *     OCTANT8 $18  major right, minor up      SUD=1 AUL=0 SUL=1
 *
 * Which is why the ORACLE for simpleline is the LINE'S GEOMETRY and not
 * a table of register values: if the derivation above were wrong the
 * lines would come out wrong, in a way the geometric assertions catch.
 */

/* node02DE clearmem.asm, with the corpus footnote's correction applied:
 * "Roy Schneider says (in March 2019): I found a bug in the Blitter
 * based memory clear function [...] This must be 'd1'. Othwerwise you
 * overwrite memory." [sic] - the `dorest` block's
 * `move.w d0,BLTSIZE(a1)` becomes `move.w d1,BLTSIZE(a1)`.
 * Entry point `clearmem` is at word offset 8. */
static const uint16_t k_clearmem_fixed[51] = {
    0x0829u, 0x0006u, 0x0002u, 0x0829u, 0x0006u, 0x0002u, 0x66F8u, 0x4E75u,
    0x43F9u, 0x00DFu, 0xF000u, 0x6100u, 0xFFE8u, 0x2348u, 0x0054u, 0x4269u,
    0x0066u, 0xE280u, 0x4269u, 0x0042u, 0x337Cu, 0x0100u, 0x0040u, 0x723Fu,
    0xC240u, 0x670Cu, 0x9081u, 0x0081u, 0x0000u, 0x0040u, 0x3341u, 0x0058u,
    0x323Cu, 0xFFC0u, 0xC240u, 0x670Au, 0x9081u, 0x6100u, 0xFFB4u, 0x3341u,
    0x0058u, 0x4840u, 0x670Eu, 0x4241u, 0x6100u, 0xFFA6u, 0x3341u, 0x0058u,
    0x5340u, 0x66F4u, 0x4E75u
};

/* The same listing AS PRINTED - the one word that differs is at index
 * 39: $3340 (`move.w d0,BLTSIZE(a1)`) against $3341 (`move.w d1,...`). */
static const uint16_t k_clearmem_printed[51] = {
    0x0829u, 0x0006u, 0x0002u, 0x0829u, 0x0006u, 0x0002u, 0x66F8u, 0x4E75u,
    0x43F9u, 0x00DFu, 0xF000u, 0x6100u, 0xFFE8u, 0x2348u, 0x0054u, 0x4269u,
    0x0066u, 0xE280u, 0x4269u, 0x0042u, 0x337Cu, 0x0100u, 0x0040u, 0x723Fu,
    0xC240u, 0x670Cu, 0x9081u, 0x0081u, 0x0000u, 0x0040u, 0x3341u, 0x0058u,
    0x323Cu, 0xFFC0u, 0xC240u, 0x670Au, 0x9081u, 0x6100u, 0xFFB4u, 0x3340u,
    0x0058u, 0x4840u, 0x670Eu, 0x4241u, 0x6100u, 0xFFA6u, 0x3341u, 0x0058u,
    0x5340u, 0x66F4u, 0x4E75u
};

/* node02DF simpleline.asm, verbatim. Entry at word offset 0. */
static const uint16_t k_simpleline[101] = {
    0x43F9u, 0x00DFu, 0xF000u, 0x9440u, 0x6B00u, 0x002Eu, 0x9641u, 0x6B00u,
    0x0014u, 0xB443u, 0x6B06u, 0x7A11u, 0x6000u, 0x0044u, 0xC543u, 0x7A01u,
    0x6000u, 0x003Cu, 0x4443u, 0xB443u, 0x6B06u, 0x7A19u, 0x6000u, 0x0030u,
    0xC543u, 0x7A05u, 0x6000u, 0x0028u, 0x4442u, 0x9641u, 0x6B12u, 0xB443u,
    0x6B06u, 0x7A15u, 0x6000u, 0x0018u, 0xC543u, 0x7A09u, 0x6000u, 0x0010u,
    0x4443u, 0xB443u, 0x6B04u, 0x7A1Du, 0x6004u, 0xC543u, 0x7A0Du, 0xC2C4u,
    0xE898u, 0xD040u, 0xD1C1u, 0xD0C0u, 0x4840u, 0x0040u, 0x0BFAu, 0xE54Bu,
    0xD442u, 0x3202u, 0xEB49u, 0x0641u, 0x0042u, 0x0829u, 0x0006u, 0x0002u,
    0x0829u, 0x0006u, 0x0002u, 0x66F8u, 0x3343u, 0x0062u, 0x9642u, 0x48C3u,
    0x2343u, 0x0050u, 0x6A04u, 0x0045u, 0x0040u, 0x3340u, 0x0040u, 0x3345u,
    0x0042u, 0x3344u, 0x0060u, 0x3344u, 0x0066u, 0x9642u, 0x3343u, 0x0064u,
    0x337Cu, 0x8000u, 0x0074u, 0x7AFFu, 0x2345u, 0x0044u, 0x2348u, 0x0048u,
    0x2348u, 0x0054u, 0x3341u, 0x0058u, 0x4E75u
};

/* node02E0 rotatebits.asm, verbatim. Entry at word offset 0. */
static const uint16_t k_rotatebits[66] = {
    0x45F9u, 0x00DFu, 0xF000u, 0x4A40u, 0x6700u, 0x0078u, 0x47EAu, 0x0002u,
    0x7406u, 0x0513u, 0x0513u, 0x66FCu, 0x76E2u, 0x2543u, 0x0050u, 0x357Cu,
    0xFFC4u, 0x0064u, 0x426Au, 0x0062u, 0x357Cu, 0x0002u, 0x0060u, 0x357Cu,
    0x0002u, 0x0066u, 0xE859u, 0x0241u, 0xF000u, 0x0041u, 0x0BCAu, 0x3541u,
    0x0040u, 0x357Cu, 0xF049u, 0x0042u, 0x357Cu, 0x8000u, 0x0074u, 0x357Cu,
    0xFFFFu, 0x0044u, 0x357Cu, 0xFFFFu, 0x0046u, 0x2549u, 0x0048u, 0x2549u,
    0x0054u, 0x49EAu, 0x0072u, 0x4BEAu, 0x0058u, 0x323Cu, 0x0402u, 0x3618u,
    0x6008u, 0x3618u, 0x0513u, 0x0513u, 0x66FCu, 0x3883u, 0x3A81u, 0x5340u,
    0x66F0u, 0x4E75u
};

#define CLEAR_TARGET 0x00030000u
#define LINE_PLANE   0x00048000u
#define RB_RASTER    0x00060000u
#define RB_ARRAY     0x00060100u

static am_status_t boot_listing(am_machine_t *m, const uint16_t *prog, unsigned words,
                                uint32_t entry)
{
    unsigned char vector_image[8];
    am_status_t status;
    unsigned i;

    status = compose(m);
    if (status != AM_OK) {
        return status;
    }
    for (i = 0u; i < words; i++) {
        put(m, PROGRAM_BASE + 2u * i, prog[i]);
    }
    vector_image[0] = (unsigned char)(INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(entry >> 24);
    vector_image[5] = (unsigned char)((entry >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((entry >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(entry & 0xFFu);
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
    /* The routine RETURNS - every one of the three ends in RTS - so it
     * needs somewhere to return TO. The sentinel address is never
     * executed; the runner stops when the PC reaches it. */
    m->cpu.ssp -= 4u;
    (void)am_memory_storage_write32(&m->memory, m->cpu.ssp, HALT_ADDR);
    park_the_copper(m);
    blitter_dma_only(m);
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

static void finish_blit(am_machine_t *m, unsigned limit)
{
    unsigned guard = 0u;

    while (m->chipset.blt_busy != 0u && guard < limit) {
        (void)elapse(m, 1u);
        guard++;
    }
}

/* The plane's pixel accessor, in the byte layout a bitplane has: pixel
 * x of row y is bit 7 - (x & 7) of byte (y * bytes_per_row) + (x >> 3),
 * which is the same bit the blitter's word view calls 15 - (x & 15). */
static int plane_pixel(am_machine_t *m, uint32_t base, unsigned bytes_per_row,
                       unsigned x, unsigned y)
{
    uint16_t word = peek(m, base + (uint32_t)(y * bytes_per_row) + (uint32_t)((x >> 4) * 2u));

    return (int)((word >> (15u - (x & 15u))) & 1u);
}

static void test_group7_listings(void)
{
    unsigned i;
    unsigned j;
    unsigned steps;
    int ok;

    printf("test_group7_listings\n");

    /* ================= clearmem.asm, the CORRECTED form ============== */
    CHECK(boot_listing(&g_m, k_clearmem_fixed, 51u, PROGRAM_BASE + 0x10u) == AM_OK,
          "clearmem.asm (corrected) boots");
    for (i = 0u; i < 2048u; i++) {
        put(&g_m, CLEAR_TARGET + 2u * i, 0xFFFFu);
    }
    g_m.cpu.a[0] = CLEAR_TARGET;
    g_m.cpu.d[0] = 4096u;                       /* bytes; 2048 words */
    steps = run_listing(&g_m, 5000u);
    CHECK(steps < 5000u && g_m.cpu.pc == HALT_ADDR,
          "...and RETURNS with the blit still in progress, exactly as its own comment "
          "says (\"When this routine returns, the last blit is started and might not be "
          "finished\")");
    CHECK(g_m.chipset.blt_width == 64u && g_m.chipset.blt_height == 32u,
          "the corrected `d1` form issues ONE blit of h = 32, w = 64 - 2048 words, "
          "which is exactly the region asked for");
    finish_blit(&g_m, 20000u);
    ok = 1;
    for (i = 0u; i < 2048u; i++) {
        if (peek(&g_m, CLEAR_TARGET + 2u * i) != 0x0000u) { ok = 0; }
    }
    CHECK(ok,
          "*** clearmem.asm CLEARS ITS REGION: 2048 words of $FFFF are 2048 words of "
          "$0000. BLTCON0 = DEST alone means USED with LF = $00 - no minterm set, so "
          "the destination is zero whatever the sources are");
    CHECK(g_m.chipset.blt_pt[3] == CLEAR_TARGET + 4096u,
          "*** and node0020's CONTINUATION PROPERTY holds - the property this listing "
          "exists to demonstrate: \"after the blitter is finished, it will contain the "
          "last data address (plus increment and modulo)\", which is what lets the "
          "routine chain its blits without reloading BLTDPT");

    /* ================= clearmem.asm, AS PRINTED ====================== */
    CHECK(boot_listing(&g_m, k_clearmem_printed, 51u, PROGRAM_BASE + 0x10u) == AM_OK,
          "clearmem.asm as printed boots");
    for (i = 0u; i < 2048u; i++) {
        put(&g_m, CLEAR_TARGET + 2u * i, 0xFFFFu);
    }
    put(&g_m, CLEAR_TARGET + 0x10000u, 0xFFFFu);        /* far outside the region */
    g_m.cpu.a[0] = CLEAR_TARGET;
    g_m.cpu.d[0] = 4096u;
    steps = run_listing(&g_m, 5000u);
    CHECK(steps < 5000u && g_m.cpu.pc == HALT_ADDR, "...and returns");
    CHECK(g_m.chipset.blt_width == 64u && g_m.chipset.blt_height == 1024u,
          "*** THE PRINTED BUG, EXACTLY: `move.w d0,BLTSIZE(a1)` follows "
          "`sub.l d1,d0`, and because d1 captured the whole of d0's low word the "
          "subtraction leaves that word at ZERO - so BLTSIZE is written $0000, which "
          "F-BL4 decodes as h = 1024, w = 64. The listing issues a 128 K-WORD blit in "
          "place of a 2048-word one, which is the corpus footnote's \"Othwerwise you "
          "overwrite memory\" [sic] as a number");
    finish_blit(&g_m, 400000u);
    CHECK(peek(&g_m, CLEAR_TARGET + 0x10000u) == 0x0000u,
          "...and the overwrite is real: a word 64 KB past the region asked for is "
          "cleared too");
    CHECK(g_m.chipset.blt_pt[3] == ((CLEAR_TARGET + 2u * 65536u) & PT_MASK),
          "...while the CONTINUATION PROPERTY holds in BOTH cases - the D pointer ends "
          "65,536 words on rather than 2048, which is precisely why the chained blits "
          "that follow are displaced");

    /* ================= simpleline.asm, all eight octants ============= */
    {
        static const int endpoints[8][4] = {
            /* dx>0 dy>0 |dx|>|dy| : octant 1 */ { 8, 8, 40, 20 },
            /* dx>0 dy>0 |dy|>|dx| : octant 2 */ { 8, 8, 20, 40 },
            /* dx>0 dy<0 |dy|>|dx| : octant 7 */ { 8, 50, 20, 18 },
            /* dx>0 dy<0 |dx|>|dy| : octant 8 */ { 8, 50, 40, 38 },
            /* dx<0 dy>0 |dx|>|dy| : octant 4 */ { 40, 8, 8, 20 },
            /* dx<0 dy>0 |dy|>|dx| : octant 3 */ { 40, 8, 28, 40 },
            /* dx<0 dy<0 |dx|>|dy| : octant 5 */ { 40, 50, 8, 38 },
            /* dx<0 dy<0 |dy|>|dx| : octant 6 */ { 40, 50, 28, 18 }
        };
        unsigned bytes_per_row = 8u;
        unsigned rows = 64u;
        unsigned oct;

        for (oct = 0u; oct < 8u; oct++) {
            int x1 = endpoints[oct][0];
            int y1 = endpoints[oct][1];
            int x2 = endpoints[oct][2];
            int y2 = endpoints[oct][3];
            int dx = x2 - x1;
            int dy = y2 - y1;
            int adx = (dx < 0) ? -dx : dx;
            int ady = (dy < 0) ? -dy : dy;
            int major = (adx > ady) ? adx : ady;
            unsigned lit = 0u;
            int off_line = 0;
            int per_major_ok = 1;

            CHECK(boot_listing(&g_m, k_simpleline, 101u, PROGRAM_BASE) == AM_OK,
                  "simpleline.asm boots");
            for (i = 0u; i < rows * bytes_per_row / 2u; i++) {
                put(&g_m, LINE_PLANE + 2u * i, 0x0000u);
            }
            g_m.cpu.d[0] = (uint32_t)x1;
            g_m.cpu.d[1] = (uint32_t)y1;
            g_m.cpu.d[2] = (uint32_t)x2;
            g_m.cpu.d[3] = (uint32_t)y2;
            g_m.cpu.d[4] = bytes_per_row;
            g_m.cpu.a[0] = LINE_PLANE;
            (void)run_listing(&g_m, 5000u);
            finish_blit(&g_m, 20000u);

            for (i = 0u; i < rows; i++) {
                for (j = 0u; j < bytes_per_row * 8u; j++) {
                    if (plane_pixel(&g_m, LINE_PLANE, bytes_per_row, j, i) != 0) {
                        int px = (int)j;
                        int py = (int)i;
                        long e = (long)dy * (long)(px - x1) - (long)dx * (long)(py - y1);

                        lit++;
                        if (e < 0) { e = -e; }
                        if (e > (long)major) { off_line = 1; }
                    }
                }
            }
            CHECK(plane_pixel(&g_m, LINE_PLANE, bytes_per_row,
                              (unsigned)x1, (unsigned)y1) == 1,
                  "*** simpleline.asm: the FIRST endpoint (x1, y1) is set exactly");
            CHECK(plane_pixel(&g_m, LINE_PLANE, bytes_per_row,
                              (unsigned)x2, (unsigned)y2) == 1,
                  "...and the SECOND endpoint (x2, y2) is set exactly - which is what "
                  "makes the octant decoding, the Bresenham stepper and the accumulator "
                  "sign all correct together");
            CHECK(lit == (unsigned)(major + 1),
                  "...and the line is EXACTLY major + 1 pixels long - one pixel per "
                  "major-axis step, node0129's own h = dx + 1");
            CHECK(!off_line,
                  "...and every lit pixel lies within one pixel of the true line: "
                  "|dy*(x-x1) - dx*(y-y1)| <= max(|dx|,|dy|), the Bresenham bound");
            for (i = 0u; i < (unsigned)(major + 1); i++) {
                unsigned count = 0u;

                if (adx >= ady) {
                    int px = (dx > 0) ? (x1 + (int)i) : (x1 - (int)i);

                    for (j = 0u; j < rows; j++) {
                        if (plane_pixel(&g_m, LINE_PLANE, bytes_per_row,
                                        (unsigned)px, j) != 0) {
                            count++;
                        }
                    }
                } else {
                    int py = (dy > 0) ? (y1 + (int)i) : (y1 - (int)i);

                    for (j = 0u; j < bytes_per_row * 8u; j++) {
                        if (plane_pixel(&g_m, LINE_PLANE, bytes_per_row,
                                        j, (unsigned)py) != 0) {
                            count++;
                        }
                    }
                }
                if (count != 1u) { per_major_ok = 0; }
            }
            CHECK(per_major_ok,
                  "...and EXACTLY ONE pixel on every major-axis coordinate of the span, "
                  "which is the property a line-draw mode exists to give");
        }
    }

    /* ================= rotatebits.asm, the transposition ============= */
    for (i = 0u; i < 3u; i++) {
        static const unsigned bits[3] = { 0u, 5u, 15u };
        unsigned d1 = bits[i];
        uint16_t raster = 0xB39Du;
        int transposed_ok = 1;
        int rest_clean = 1;

        CHECK(boot_listing(&g_m, k_rotatebits, 66u, PROGRAM_BASE) == AM_OK,
              "rotatebits.asm boots");
        put(&g_m, RB_RASTER, raster);
        for (j = 0u; j < 16u; j++) {
            put(&g_m, RB_ARRAY + 2u * j, 0x0000u);
        }
        g_m.cpu.d[0] = 1u;              /* one raster word */
        g_m.cpu.d[1] = d1;              /* the bit to set in each array word */
        g_m.cpu.a[0] = RB_RASTER;
        g_m.cpu.a[1] = RB_ARRAY;
        (void)run_listing(&g_m, 5000u);
        finish_blit(&g_m, 20000u);
        for (j = 0u; j < 16u; j++) {
            uint16_t w = peek(&g_m, RB_ARRAY + 2u * j);
            unsigned want = (unsigned)((raster >> (15u - j)) & 1u);
            unsigned got = (unsigned)((w >> (15u - d1)) & 1u);

            if (got != want) { transposed_ok = 0; }
            if ((uint16_t)(w & (uint16_t)~(uint16_t)(1u << (15u - d1))) != 0x0000u) {
                rest_clean = 0;
            }
        }
        CHECK(transposed_ok,
              "*** rotatebits.asm TRANSPOSES a raster word into sixteen array words: "
              "word k's bit (15 - d1) is raster bit (15 - k). This is the release's "
              "sharpest LINE-mode oracle - it exercises START (the pixel's position in "
              "the word), the texture (BSH = 15, one bit per pixel, rotating LEFT), the "
              "vertical major step through BLTCMOD (C and D both - C-BL21, ADR-0036 A1; "
              "the listing loads BLTDMOD = BLTCMOD), the C fetch and the D write "
              "of the SAME word in one pixel's cycle, and the $CA minterm, all at once");
        CHECK(rest_clean,
              "...and NOTHING ELSE in those words changed: LF $CA is AB + ~AC, so every "
              "bit but the pixel's is the C word read back unaltered - which is only "
              "true if the C fetch happens BEFORE the D write inside the same pixel's "
              "four-slot cycle (C-BL3)");
    }
}

/* ================================================================== *
 * GROUP 8 - C-15 invariance, reset and determinism (D11.6)
 * ================================================================== */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    return (am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)
        && memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) == 0
        && memcmp(&a->timing, &b->timing, sizeof(a->timing)) == 0;
}

static void test_group8_invariance_and_reset(void)
{
    const uint8_t *bytes;
    size_t i;
    size_t offset;
    size_t span;
    int all_zero;
    unsigned line;

    printf("test_group8_invariance_and_reset\n");

    /* ---- every D1 scalar resets to 0 (C-BL8) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAPTL, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBPTH, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBPTL, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCPTH, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCPTL, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTDPTL, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAMOD, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBMOD, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCMOD, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTDMOD, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBDAT, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCDAT, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, 0xFFFFu);
    (void)elapse(&g_m, 40u);
    CHECK(g_m.chipset.blt_busy != 0u && g_m.chipset.blt_con0 == 0xFFFFu,
          "every blitter scalar is dirty and a blit is in progress");
    CHECK(am_chipset_reset(&g_m.chipset) == AM_OK, "am_chipset_reset returns AM_OK");
    bytes = (const uint8_t *)&g_m.chipset;
    offset = (size_t)((const uint8_t *)&g_m.chipset.blt_con0 - bytes);
    span = (size_t)((const uint8_t *)&g_m.chipset.dma_slot_taken - bytes) + 1u - offset;
    all_zero = 1;
    for (i = 0u; i < span; i++) {
        if (bytes[offset + i] != 0u) { all_zero = 0; }
    }
    CHECK(all_zero,
          "*** EVERY BYTE of the blitter's block is 0 after am_chipset_reset - all "
          "twenty-eight scalars, on their own lines, because reset may not memset the "
          "struct and one omission is a non-deterministic machine after a RESET "
          "instruction. C-BL8 is a CONVENTION over a corpus silence (node0029's "
          "\"cleared by power-on reset\" is written for COPCON and there is no "
          "blitter-specific reset statement); trigger, a source stating a non-zero value");
    CHECK(g_m.chipset.blt_busy == 0u && g_m.chipset.blt_zero == 0u,
          "...so BBUSY = BZERO = 0 at reset, which is exactly what interpretation I-7 "
          "rendered BEFORE this release: DMACONR is CONTINUOUS across R0426 for a "
          "machine that never blits");

    /*
     * ---- C-15 INVARIANCE: a machine that never writes BLTSIZE.
     *
     * The three things R0426 added to the common path are the head clear
     * of `dma_slot_taken`, its three producers' writes, and the arbiter's
     * third predicate. None of them may be observable without a blit,
     * and this is the assertion that says so: a whole PAL frame with
     * bitplanes, the Copper and sprites all live, and the blitter never
     * started.
     */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    for (i = 0u; i < 2u; i++) {
        am_machine_t *m = (i == 0u) ? &g_a : &g_b;

        list_put(m, COPPER_LIST, 0u, 0x0108u, 0x1234u);
        list_put(m, COPPER_LIST, 1u, 0x010Au, 0x5678u);
        list_put(m, COPPER_LIST, 2u, 0xFFFFu, 0xFFFEu);
        arm_copper(m, COPPER_LIST);
        chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(2u << 12));
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0xF4C1u);
        chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
        chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
        chip_write(m, AM_CHIPSET_CUSTOM_SPR0PTL, 0x3000u);
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN
                              | DMACON_COPEN | DMACON_SPREN | DMACON_BLTEN));
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "identically configured, they are byte-identical before the frame");
    for (line = 0u; line < FRAME_LINES; line++) {
        (void)elapse(&g_a, LINE_CCK);
        (void)elapse(&g_b, LINE_CCK);
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and byte-identical after a WHOLE PAL FRAME - 70,824 colour clocks with "
          "display DMA, a Copper list and sprite DMA all live and BLTEN set, and no "
          "blit ever started. Every blitter scalar is a scalar in am_chipset_t, so the "
          "existing cross-instance memcmp determinism suites cover the new block for "
          "nothing (ADR-0036 D1)");
    CHECK(g_a.chipset.blt_busy == 0u && g_a.chipset.blt_claimed == 0u
          && g_a.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE
          && g_a.chipset.blt_cpu_denied == 0u && g_a.chipset.blt_deny_count == 0u,
          "...and the blitter's own scalars are all still 0 - blt_tick's no-blit path "
          "clears the monitor pair every colour clock, so the frame leaves no residue "
          "for a later blit to inherit");
    CHECK(g_a.chipset.bpl1mod == (int16_t)0x1234
          && g_a.chipset.bpl2mod == (int16_t)0x5678,
          "...while the frame really did run: the Copper list executed");
    CHECK(g_a.chipset.dma_slot_taken == 0u || g_a.chipset.dma_slot_taken == 1u,
          "`dma_slot_taken` is the tick's own per-colour-clock scalar - cleared at the "
          "head of every tick, set by whichever fixed-slot engine transfers, read by "
          "nobody while no blit runs (which is why C-15 holds at all)");
}

/* ================================================================== */
int main(void)
{
    printf("R0426 Blitter - Custom Chipset acceptance suite\n");
    printf("ADR-0036 D1-D8; the eight groups of specs/blitter_implementation.md S-8\n\n");

    test_group1_decode();
    test_group2_table_6_2();
    test_group3_area_datapath();
    test_group4_area_fill();
    test_group5_status();
    test_group6_contention();
    test_group7_listings();
    test_group8_invariance_and_reset();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL BLITTER CHECKS PASSED\n");
        return 0;
    }
    printf("%d BLITTER CHECK(S) FAILED\n", g_failures);
    return 1;
}
