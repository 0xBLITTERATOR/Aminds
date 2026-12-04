/*
 * test_denise_sprites.c
 *
 * Host-Side Automated Validation for R0428 - Custom Chipset: DENISE,
 * PART 2 - THE SPRITE SERIALIZERS, ATTACHMENT, VIDEO PRIORITY AND THE
 * MERGE (ADR-0038, RATIFIED by Francesco 2026-09-03 after three blind
 * Opus Gate 2 attempts). Same tiny, dependency-free [PASS]/[FAIL] style
 * as every other test file here.
 *
 * THE FOURTEEN GROUPS BELOW ARE ADR-0038 D8's FOURTEEN GATE 4
 * OBLIGATIONS - 1 to 11 with 9a, 9b and 9c between 9 and 10 - one group
 * each, in D8's own order, and the mapping is stated in
 * releases/R0428_Denise_Sprites/specs/denise_sprites_implementation.md
 * Sec S-9. Obligation 11 (the structural checks) is
 * tests/check_denise_structure.sh, not this file, because it is a
 * grep-level check on the SOURCE and not on a running machine; group 11
 * here asserts the RUNTIME consequences of the same facts and names the
 * script.
 *
 * WHAT IS UNDER TEST. Four genuinely new shapes ride with this release
 * and every assertion below is about one of them:
 *
 *   EIGHT COMPARATOR/SERIALIZER   per channel, a horizontal comparator
 *   PAIRS AT LORES RESOLUTION     against HSTART and two 16-bit
 *   INSIDE A HIRES PIPELINE       parallel-to-serial converters that
 *                                 shift ONCE PER LORES PIXEL, whatever
 *                                 the playfield's resolution (F-DS3,
 *                                 F-DS9, ADR-0038 D3)
 *   THE ATTACH MECHANISM          two channels become ONE four-bit
 *                                 object when the ODD channel's CTL
 *                                 bit 7 is set (F-DS5, Tables 4-5/4-7)
 *   A NON-TRANSITIVE PRIORITY     a sprite group g is in front of PFn
 *   RESOLVER                      iff g < PFnP, and the manual's own
 *                                 worked case (node0159, Figure 7-3)
 *                                 is cyclic: PF1 > SP01 > PF2 > PF1
 *   A THIRD DISPLAY BUFFER        den_spr, one presence bit per
 *                                 channel per hires period, recorded
 *                                 on EVERY period, window or border
 *                                 alike, published through the
 *                                 accessor's third pointer (D5, C-DS4)
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   1. node02D2's sprite_display.asm, RUN AS A PROGRAM on the model's
 *      own 68000 (group 1). Commodore wrote it, the manual prints it,
 *      it runs on real hardware, and nothing in it was authored here.
 *      Its own spaceship structure ($6D60,$7200 and five descriptor
 *      pairs, node00BD) is the picture's data; the colours are the
 *      listing's own COLOR17/18/19 writes.
 *   2. node00C6's PRINTED PICTURE of the attached spaceship - the five
 *      lines "0000154444510000" ... - reproduced pixel by pixel from
 *      the same node's two data structures (group 2). This is the
 *      strongest oracle in the release: the manual prints both the
 *      inputs and the answer.
 *   3. node02D3's sprite_move.asm LIMITS, driven through the real
 *      program's own sprite structure the way that program writes it -
 *      bytes at $25000/$25001/$25002 (group 8). The coordinate axis is
 *      the one thing three Gate 2 attempts moved, and this is its
 *      regression test.
 *   4. THE MANUAL'S OWN TABLES AND WORKED CASES, quoted at the
 *      assertion that rests on them: Table 4-5 (attached codes), Table
 *      4-6 (17-19 / 21-23 / 25-27 / 29-31), node00C6's revert sentence
 *      (17-19 and 20, 24, 28), Figure 4-11 and node0156 (the lower
 *      number in front), Table 7-2 (g < v), node0159's "Be careful"
 *      box and its worked cyclic case (Figure 7-3), node00BE's vertical
 *      bar, node00C7's manual mode, node006F/node00B4's clipping.
 *   5. ADR-0038's own decisions D1-D7. Where a decision is a CONVENTION
 *      (C-DS1 .. C-DS10) or a READING the ADR's text needed to compile
 *      at all, the assertion SAYS SO in its own message, so the
 *      divergence stays visible in the test output and not only in a
 *      document.
 *
 * THE PERIOD INDEX, once, because every assertion below uses it. The
 * Display Representation has ONE ENTRY PER HIRES PIXEL PERIOD, four per
 * colour clock, and on a line that starts at hpos 0 the entry index is
 * u = 4*hpos + q for q = 0..3. Its LORES POSITION is exactly u / 2, and
 * a sprite pixel is a LORES pixel: sprite pixel k of a sprite whose
 * HSTART is h occupies lores position h + k, i.e. the period PAIR
 * (2*(h+k), 2*(h+k)+1). Sprites do not care about HIRES (F-DS9) and
 * group 7 asserts it.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED:
 *
 *   - COLLISION. CLXCON $098 and CLXDAT $00E are CLAIMED at R0429
 *     (ADR-0039 D2), which consumes the period's OWN presence and
 *     planar code inside den_tick rather than reading these buffers
 *     (ADR-0039 D1's C6); den_spr keeps the Sec 21.3 publication role
 *     ADR-0038 D5 gave it and gains no in-machine reader. This suite
 *     asserts only that the two registers now DECODE and that a CLXCON
 *     write lands - the mechanism is
 *     tests/machine/test_denise_collisions.c's.
 *   - SPRxCTL BIT 3 (SRC-3). It is ECS's SHSH0 (F-DS12) and is stored,
 *     not consumed; group 11 asserts that it changes nothing.
 *   - ANY ECS SPRITE FEATURE. SuperHires positioning, 70 ns sprites,
 *     BPLCON3/4, FMODE - Roadmap Sec 12.
 *   - SPRITE DMA SEQUENCING. VSTART/VSTOP, reuse, the field restart and
 *     the pointer cadence are R0412's and tests/machine/test_sprite_dma.c
 *     asserts them; this release adds no line to spr_tick.
 *   - PHYSICAL VIDEO OUTPUT and BARE-METAL TARGET VALIDATION. R0428 is
 *     host-side only, and any target step is Francesco's alone.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2, a full line publishes 908
 * periods and a line has 454 LORES POSITIONS, 0..453. Group 9b uses
 * that last number.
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
 * Addresses spelled as literals from node0060's own address table: a
 * test that imports its oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_SPRPOS(n)  (0x00DFF140u + 8u * (uint32_t)(n))
#define REG_SPRCTL(n)  (0x00DFF142u + 8u * (uint32_t)(n))
#define REG_SPRDATA(n) (0x00DFF144u + 8u * (uint32_t)(n))
#define REG_SPRDATB(n) (0x00DFF146u + 8u * (uint32_t)(n))
#define REG_BPLCON2    0x00DFF104u
#define REG_CLXCON     0x00DFF098u
#define REG_CLXDAT     0x00DFF00Eu
#define REG_COLOR(n)   (0x00DFF180u + 2u * (uint32_t)(n))

/* Copper MOVE destinations are OFFSETS (IR1 bits 8-1, F-CP2). */
#define OFF_BPLCON2  0x0104u

/* F-AG5's Table 7-6, transcribed. */
#define DMACON_SET   0x8000u
#define DMACON_DMAEN 0x0200u
#define DMACON_BPLEN 0x0100u
#define DMACON_COPEN 0x0080u
#define DMACON_SPREN 0x0020u

/* node0022's BPLCON0 map, transcribed (F-DN2). */
#define BPLCON0_HIRES 0x8000u
#define BPLCON0_HOMOD 0x0800u
#define BPLCON0_DBLPF 0x0400u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))

/* node0022's BPLCON2 map (F-DS6, Table 7-1) - transcribed, not
 * imported: PF2PRI bit 6, PF2P2-0 bits 5-3, PF1P2-0 bits 2-0. */
#define BPLCON2_PF2PRI 0x0040u
#define BPLCON2_OF(pf2pri, pf2p, pf1p) \
    ((uint16_t)(((pf2pri) ? BPLCON2_PF2PRI : 0u) \
                | (((unsigned)(pf2p) & 7u) << 3) | ((unsigned)(pf1p) & 7u)))

/* node00BB/node00CE: ATT is bit 7 of the ODD sprite's control word. */
#define SPRCTL_ATT 0x0080u

/* PAL: 227 CCK per line, 312 lines, 454 lores positions per line. */
#define LINE_CCK      227u
#define FRAME_LINES   312u
#define LINE_LORES    454u

/* The palette this suite programs. Distinct 12-bit values, so no two
 * objects can be confused for one another in an assertion. */
#define C_BG    0x0111u          /* COLOR00, background and border    */
#define C_PF1   0x0222u          /* COLOR01, playfield 1 / single      */
#define C_PF2   0x0999u          /* COLOR09, playfield 2 in dual mode  */
#define C_SPR(i) ((uint16_t)(0x0300u + (unsigned)(i)))  /* COLOR16 + i */

/* Chip-RAM layout. */
#define COPPER_PARK  0x00002800u
#define COPPER_LIST  0x00002000u

/* The reset posture node02D2 boots from. */
#define INITIAL_SSP  0x00020000u
#define PROGRAM_BASE 0x00010000u
#define HALT_ADDR    0x0001F000u

/* ------------------------------------------------------------------ *
 * Harness - the R0427 suite's own helpers, reused unchanged in shape.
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
 * The two write paths, exactly as every chipset suite since R0410 uses
 * them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a channel can be armed at an exactly known
 *                  colour clock. Every timing assertion needs it.
 *   bus_write16() - through $DFF000, the historically faithful path.
 *                  Group 11 drives the sprite registers with it, and
 *                  group 1's listing reaches them from the 68000.
 */
/*
 * R0446 (ADR-0054 D4) - THE OBSERVATION SYNC. Since the deferred Denise,
 * den_tick's per-clock work runs at the first OBSERVATION after its
 * clock. A program cannot tell - every path it can read flushes
 * internally - but this suite reads Denise's pipeline state and the
 * sprite converters DIRECTLY out of am_chipset_t, which is the
 * population D4 puts outside the contract and hands this entry point.
 * A sync is observationally neutral (D1), so no assertion here is
 * weakened by it.
 */
static void den_sync(am_machine_t *m)
{
    (void)am_machine_denise_continue(m);
}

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

/* One word into chip RAM through the UNTIMED storage path. */
static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/* One BYTE into chip RAM - node02D3's own access shape: sprite_move.asm
 * moves single bytes into $25000, $25001 and $25002. */
static void put_byte(am_machine_t *m, uint32_t address, uint8_t value)
{
    uint16_t word = 0u;
    uint32_t even = address & ~1u;

    (void)am_memory_storage_read16(&m->memory, even, &word);
    if ((address & 1u) != 0u) {
        word = (uint16_t)((word & 0xFF00u) | value);
    } else {
        word = (uint16_t)((word & 0x00FFu) | (uint16_t)((uint16_t)value << 8));
    }
    (void)am_memory_storage_write16(&m->memory, even, word);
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
 * A LORES POSITION'S COLOUR, and the pair test that comes with it.
 * Every lores position is TWO hires periods and they must be identical
 * (F-DS9 for sprites, F-DN6 for the playfield); `pair_ok` is checked at
 * the same time so no assertion below can pass on a half-written pixel.
 */
static int g_pair_ok = 1;

static uint16_t at(const am_display_line_t *l, unsigned p)
{
    unsigned u = 2u * p;

    if (l->colour == NULL || u + 1u >= (unsigned)l->units) {
        g_pair_ok = 0;
        return 0xEEEEu;
    }
    if (l->colour[u] != l->colour[u + 1u]) {
        g_pair_ok = 0;
    }
    return l->colour[u];
}

/* The presence byte at a lores position (both periods, checked equal). */
static uint8_t spr_at(const am_display_line_t *l, unsigned p)
{
    unsigned u = 2u * p;

    if (l->sprites == NULL || u + 1u >= (unsigned)l->units) {
        g_pair_ok = 0;
        return 0xEEu;
    }
    if (l->sprites[u] != l->sprites[u + 1u]) {
        g_pair_ok = 0;
    }
    return l->sprites[u];
}

/* The planar code at a lores position. */
static uint8_t code_at(const am_display_line_t *l, unsigned p)
{
    unsigned u = 2u * p;

    if (l->code == NULL || u + 1u >= (unsigned)l->units) {
        g_pair_ok = 0;
        return 0xEEu;
    }
    return l->code[u];
}

/*
 * SPRxPOS / SPRxCTL COMPOSED FROM F-SP3's OWN BIT MAP, not from the
 * implementation: POS = SV7-0 : SH8-1, CTL = EV7-0 : ATT . 0 0 0 . SV8 .
 * EV8 . SH0. HSTART is the NINE-BIT lores-pixel position SH8-1:SH0.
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

/* Fresh data into an already-armed channel, node00C7's order again. */
static void feed_sprite(am_machine_t *m, unsigned n, uint16_t data, uint16_t datb)
{
    uint8_t base = (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n);

    chip_write(m, (uint8_t)(base + 3u), datb);
    chip_write(m, (uint8_t)(base + 2u), data);
}

static void disarm_sprite(am_machine_t *m, unsigned n)
{
    uint8_t base = (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n);

    chip_write(m, (uint8_t)(base + 1u), 0x0000u);
}

/*
 * THE STAGE every register-driven group runs on: a machine past line 0,
 * the Copper parked, the display window WIDE OPEN (DIWSTRT $0000 =
 * HSTART 0 / VSTART 0, DIWSTOP $00FF = HSTOP 255 + 256 = 511 and VSTOP
 * 0 with V8 forced to /V7 = 1, i.e. line 256 - F-DN8), no playfield
 * (BPU = 0), and the palette above. BPLCON2 puts every sprite group in
 * front of every playfield, which is sprite_display.asm's own $0024.
 */
static int stage(am_machine_t *m, uint16_t bplcon0, uint16_t bplcon2)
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
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2, bplcon2);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 0u), C_BG);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 1u), C_PF1);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 9u), C_PF2);
    for (i = 0u; i < 16u; i++) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 16u + i), C_SPR(i));
    }
    g_pair_ok = 1;
    return finish_line(m);
}

/*
 * THE PLAYFIELD PROBE, when a group needs real pixels under the sprite.
 * The six latches are written at colour clock h with no machine time
 * spent, so den_load fires there; ADR-0037 D3's tap puts the word's
 * first pixel at period 4*(h + 1) + 6, i.e. LORES POSITION 2*h + 5, and
 * the word covers sixteen lores positions from there. Consecutive
 * writes eight colour clocks apart therefore tile the line without a
 * gap. The arithmetic is ADR-0037's, not this implementation's.
 */
#define PLAY_LORES(h) (2u * (unsigned)(h) + 5u)

static void load_latches(am_machine_t *m, const uint16_t words[6])
{
    chip_write(m, AM_CHIPSET_CUSTOM_BPL2DAT, words[1]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL3DAT, words[2]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL4DAT, words[3]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL5DAT, words[4]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL6DAT, words[5]);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1DAT, words[0]);   /* the trigger, last */
}

/* Tiles `runs` words from colour clock `first_h`, then finishes the
 * line and hands back the completed one. */
static int probe_line(am_machine_t *m, const uint16_t words[6], unsigned first_h,
                      unsigned runs, am_display_line_t *out)
{
    unsigned r;

    for (r = 0u; r < runs; r++) {
        if (!drive_to_hpos(m, (uint16_t)(first_h + 8u * r))) {
            return 0;
        }
        load_latches(m, words);
    }
    if (!finish_line(m)) {
        return 0;
    }
    *out = line_of(m);
    return 1;
}

/*
 * THE SPRITE CODE OF A PIXEL, spelled from F-DS5's own sentence and NOT
 * read out of the model: "The first word is stored in SPRxDATA and the
 * second word in SPRxDATB" (node00C8) and "The bits in the high order
 * color descriptor word contribute the leftmost digit ... the low order
 * word contributes the rightmost digit" (node00BC), with Table 4-1
 * putting the LOW word first in memory. So DATA is code bit 0 and DATB
 * is code bit 1, MSB first on the left (node00CD).
 */
static unsigned sprite_code(uint16_t data, uint16_t datb, unsigned k)
{
    unsigned a = ((unsigned)data >> (15u - k)) & 1u;
    unsigned b = ((unsigned)datb >> (15u - k)) & 1u;

    return (b << 1) | a;
}

/* ================================================================== *
 * GROUP 1 - node02D2's sprite_display.asm, RUN AS A PROGRAM (D8.1)
 * ================================================================== *
 *
 * THE STRONGEST ORACLE IN THE RELEASE, for the reason R0427's group 1
 * was: nothing in this program was authored here. Commodore wrote it,
 * node02D2 prints it, and it runs on real hardware.
 *
 * HOW THE WORDS BELOW WERE PRODUCED, stated because Manifest Sec 7.2
 * forbids an unexplained constant: the listing was assembled from the
 * corpus text with m68k-linux-gnu-as -m68000 and the resulting .text
 * section emitted as this array - the R0426/R0427 procedure, unchanged.
 * THE ASSEMBLER IS A DEVELOPMENT AID AND NOT A TEST DEPENDENCY:
 * `verify` must run on a clean checkout with no m68k cross toolchain,
 * which is why the words are committed and the source sits in the
 * comment below.
 *
 * WHAT HAD TO BE SUPPLIED, the same one thing R0426 and R0427 recorded:
 * the listing `include`s hw_examples.i and uses its symbols. THAT FILE
 * IS NOT IN THE AUTHORIZED TECHNICAL GROUND TRUTH (Manifest Sec 4.3.1),
 * so its values are NOT transcribed from memory: CUSTOM = $DFF000 and
 * every register offset come from node0060's address table (COLOR17 =
 * $180 + 2*17 = $1A2, and so on), DMAF_SETCLR $8000, DMAF_MASTER $0200,
 * DMAF_RASTER $0100, DMAF_COPPER $0080, DMAF_SPRITE $0020 from
 * node0170's Table 7-6. THE READING IS CROSS-CHECKED, NOT TRUSTED: the
 * listing prints its own DMACON value as the literal $83A0, and
 * SETCLR|MASTER|RASTER|COPPER|SPRITE is exactly $83A0.
 *
 * NO SUBSTITUTION WAS NEEDED. The listing ends with a real `RTS`, which
 * returns to the harness's sentinel; nothing was changed, added or
 * removed. Word offset 90 is the Copper list image, word offset 127 the
 * spaceship structure (node00BD's own fourteen words).
 */
static const uint16_t k_spr_display[141] = {
    0x41F9u, 0x00DFu, 0xF000u, 0x317Cu, 0x1200u, 0x0100u, 0x317Cu, 0x0000u,
    0x0108u, 0x317Cu, 0x0000u, 0x0102u, 0x317Cu, 0x0024u, 0x0104u, 0x317Cu,
    0x0038u, 0x0092u, 0x317Cu, 0x00D0u, 0x0094u, 0x317Cu, 0x2C81u, 0x008Eu,
    0x317Cu, 0xF4C1u, 0x0090u, 0x317Cu, 0x0008u, 0x0180u, 0x317Cu, 0x0000u,
    0x0182u, 0x317Cu, 0x0FF0u, 0x01A2u, 0x317Cu, 0x00FFu, 0x01A4u, 0x317Cu,
    0x0F0Fu, 0x01A6u, 0x227Cu, 0x0002u, 0x0000u, 0x45FAu, 0x0056u, 0x22D2u,
    0x0C9Au, 0xFFFFu, 0xFFFEu, 0x6600u, 0xFFF6u, 0x227Cu, 0x0002u, 0x5000u,
    0x45FAu, 0x008Cu, 0x22D2u, 0x0C9Au, 0x0000u, 0x0000u, 0x6600u, 0xFFF6u,
    0x23FCu, 0x0000u, 0x0000u, 0x0003u, 0x0000u, 0x217Cu, 0x0002u, 0x0000u,
    0x0080u, 0x227Cu, 0x0002u, 0x1000u, 0x303Cu, 0x07CFu, 0x22FCu, 0xFFFFu,
    0xFFFFu, 0x51C8u, 0xFFF8u, 0x3140u, 0x0088u, 0x317Cu, 0x83A0u, 0x0096u,
    0x4E75u, 0x00E0u, 0x0002u, 0x00E2u, 0x1000u, 0x0120u, 0x0002u, 0x0122u,
    0x5000u, 0x0124u, 0x0003u, 0x0126u, 0x0000u, 0x0128u, 0x0003u, 0x012Au,
    0x0000u, 0x012Cu, 0x0003u, 0x012Eu, 0x0000u, 0x0130u, 0x0003u, 0x0132u,
    0x0000u, 0x0134u, 0x0003u, 0x0136u, 0x0000u, 0x0138u, 0x0003u, 0x013Au,
    0x0000u, 0x013Cu, 0x0003u, 0x013Eu, 0x0000u, 0xFFFFu, 0xFFFEu, 0x6D60u,
    0x7200u, 0x0990u, 0x07E0u, 0x13C8u, 0x0FF0u, 0x23C4u, 0x1FF8u, 0x13C8u,
    0x0FF0u, 0x0990u, 0x07E0u, 0x0000u, 0x0000u
};

/* node00BD's spaceship structure, at word offset 127 of the listing. */
#define SHIP_AT      127u
#define SHIP_VSTART  109u    /* POS $6D60: SV7-0 = $6D                */
#define SHIP_VSTOP   114u    /* CTL $7200: EV7-0 = $72                */
#define SHIP_HSTART  192u    /* ($60 << 1) | (CTL bit 0 = 0)          */
#define SHIP_STRUCT  0x00025000u
#define WIN_FIRST    129u    /* DIWSTRT $2C81: HSTART $81 = 129       */
#define WIN_LAST     448u    /* DIWSTOP $C1 + 256 = 449, exclusive    */
#define LIST_C00     0x0008u /* the listing's own COLOR00             */
#define LIST_C01     0x0000u /* ...and COLOR01                        */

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
    g_pair_ok = 1;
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

/* The spaceship's descriptor pair for a displayed line, read out of the
 * LISTING's own image (the oracle's data), never out of the machine. */
static void ship_words(unsigned vpos, uint16_t *data, uint16_t *datb)
{
    unsigned pair = vpos - SHIP_VSTART;

    *data = k_spr_display[SHIP_AT + 2u + 2u * pair];
    *datb = k_spr_display[SHIP_AT + 3u + 2u * pair];
}

static void test_group1_listing(void)
{
    am_display_line_t line;
    unsigned steps;
    unsigned v;
    unsigned k;
    unsigned i;

    printf("test_group1_listing\n");

    CHECK(load_listing(&g_m, k_spr_display, 141u) == AM_OK,
          "node02D2's sprite_display.asm loads");
    steps = run_listing(&g_m, 500000u);
    CHECK(steps < 500000u && g_m.cpu.pc == HALT_ADDR,
          "*** node02D2's sprite_display.asm RUNS TO COMPLETION on the model's own "
          "68000 - every register write below reached Denise through the historically "
          "faithful path, instruction by instruction, and nothing in the program was "
          "authored here");
    CHECK(g_m.chipset.bplcon0 == 0x1200u && den(&g_m)->bplcon2 == 0x0024u
              && g_m.chipset.diwstrt == 0x2C81u && g_m.chipset.diwstop == 0xF4C1u,
          "...and its control writes landed: BPLCON0 $1200 (one bitplane, lores, single "
          "playfield), BPLCON2 $0024 - \"Sprites have priority over playfields\", "
          "PF2P = PF1P = 100 - and the standard window $2C81/$F4C1");
    CHECK(den(&g_m)->colour[0] == LIST_C00 && den(&g_m)->colour[1] == LIST_C01
              && den(&g_m)->colour[17] == 0x0FF0u
              && den(&g_m)->colour[18] == 0x00FFu
              && den(&g_m)->colour[19] == 0x0F0Fu,
          "...and its five colour writes landed: COLOR00 $0008 dark blue, COLOR01 "
          "$0000 black, and the sprite's own COLOR17 $0FF0 / COLOR18 $00FF / COLOR19 "
          "$0F0F (node02D2's own comments: yellow, cyan, magenta)");
    CHECK((g_m.chipset.dmacon & DMACON_SPREN) != 0u
              && (g_m.chipset.dmacon & DMACON_DMAEN) != 0u,
          "...and DMACON $83A0 turned SPRITE DMA on, so the spaceship's data reaches "
          "SPRxDATA/SPRxDATB by the channel R0412 built, not by a test's own write");

    /*
     * THE PICTURE. VSTART $6D = 109 and VSTOP $72 = 114 (node00BD's
     * own control words), so the ship occupies lines 109-113; POS byte
     * $60 gives HSTART = ($60 << 1) | 0 = 192, so its sixteen LORES
     * pixels are positions 192-207 - 63 pixels into a window that opens
     * at 129 (ADR-0038 C-DS1; the listing's own "H = 128" comment adds
     * chapter 4's HALVED window offset 64 to an unhalved sprite axis and
     * is the recorded outlier, Gate 2 attempt 2 B1 / attempt 3 C1).
     *
     * The bitplane is filled $FFFFFFFF and BPU is 1, so every window
     * pixel that the sprite does not cover shows COLOR01 $0000; outside
     * the window the border shows COLOR00 $0008.
     */
    for (v = SHIP_VSTART; v < SHIP_VSTOP; v++) {
        uint16_t data;
        uint16_t datb;
        int ship_ok = 1;
        int seen[4];

        seen[0] = 0; seen[1] = 0; seen[2] = 0; seen[3] = 0;
        ship_words(v, &data, &datb);
        if (!run_to_completed_line(&g_m, (uint16_t)v)) {
            CHECK(0, "the machine reached the spaceship's line");
            continue;
        }
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned code = sprite_code(data, datb, k);
            uint16_t want = (code != 0u) ? den(&g_m)->colour[16u + code] : LIST_C01;

            seen[code] = 1;
            if (at(&line, SHIP_HSTART + k) != want) {
                ship_ok = 0;
            }
            if (spr_at(&line, SHIP_HSTART + k) != ((code != 0u) ? 0x01u : 0x00u)) {
                ship_ok = 0;
            }
        }
        if (v == SHIP_VSTART) {
            CHECK(line.vpos == v && ship_ok && seen[1] && seen[2] && seen[3],
                  "*** node02D2's spaceship, pixel by pixel on its FIRST line (109): "
                  "lores positions 192-207 carry the colours node00BC's own descriptor "
                  "words $0990/$07E0 select - DATA is the code's bit 0 and DATB its "
                  "bit 1 (F-DS5) - so codes 1, 2 and 3 all appear and show COLOR17, "
                  "COLOR18 and COLOR19, while code 0 is TRANSPARENT and shows the "
                  "playfield underneath (node00BC: \"never refers to a color except "
                  "background\"). den_spr carries bit 0 exactly where the code is "
                  "non-zero and nowhere else (C-DS4)");
        } else {
            char msg[512];

            (void)snprintf(msg, sizeof(msg),
                           "...and on line %u, from that line's own descriptor pair - "
                           "the ship changes shape line by line because the channel "
                           "refetches (F-DS3's reload at every comparison)", v);
            CHECK(line.vpos == v && ship_ok, msg);
        }
    }

    /* The lines above and below the structure: nothing at all. */
    {
        int clean = 1;

        if (run_to_completed_line(&g_m, (uint16_t)(SHIP_VSTOP))) {
            line = line_of(&g_m);
            for (k = 0u; k < 16u; k++) {
                if (at(&line, SHIP_HSTART + k) != LIST_C01) {
                    clean = 0;
                }
                if (spr_at(&line, SHIP_HSTART + k) != 0x00u) {
                    clean = 0;
                }
            }
        } else {
            clean = 0;
        }
        CHECK(clean,
              "line 114 - VSTOP - shows no sprite at all: the channel stops fetching "
              "at VSTOP and node00BD's all-zero terminator leaves the converters "
              "loaded with zeros, which is transparent (R0412's own state machine, "
              "consumed here and not re-modelled)");
    }

    /* The border, and the seven dummy sprites. */
    if (run_to_completed_line(&g_m, (uint16_t)(SHIP_VSTART + 1u))) {
        int border_ok = 1;
        int others_ok = 1;

        line = line_of(&g_m);
        for (i = 0u; i < WIN_FIRST; i++) {
            if (at(&line, i) != LIST_C00) {
                border_ok = 0;
            }
        }
        for (i = WIN_LAST + 1u; i < LINE_LORES; i++) {
            if (at(&line, i) != LIST_C00) {
                border_ok = 0;
            }
        }
        for (i = 0u; i < LINE_LORES; i++) {
            if ((spr_at(&line, i) & 0xFEu) != 0u) {
                others_ok = 0;
            }
        }
        CHECK(border_ok,
              "everything outside lores 129-448 is COLOR00 $0008 - the border hides "
              "sprites exactly as it hides the playfield (F-DS7, node006F: \"Adjustment "
              "of display window size affects the entire display area, including the "
              "border and the sprites\")");
        CHECK(others_ok,
              "and the SEVEN NULL SPRITES show nothing anywhere on the line: the "
              "listing points channels 1-7 at the all-zero dummy structure at $30000, "
              "whose VSTART = VSTOP = 0 means \"this sprite will not be reused in this "
              "display field\" (node00BD) - den_spr's bits 1-7 are clear at every one "
              "of the line's 454 lores positions");
    } else {
        CHECK(0, "the machine reached the ship's second line");
    }
    CHECK(g_pair_ok,
          "and every lores position read above was TWO IDENTICAL HIRES PERIODS - a "
          "sprite pixel is 1/320th of the screen whatever the playfield's resolution "
          "(F-DS9, node00B5)");
}

/* ================================================================== *
 * GROUP 2 - ATTACHMENT, against node00C6's PRINTED PICTURE (D8.2)
 * ================================================================== *
 *
 * The manual prints BOTH the inputs and the answer here, which makes
 * this the cleanest oracle in the suite. node00C6 gives the six-colour
 * spaceship as two data structures (SPRITE0 and SPRITE1, the latter
 * with the ATTACH bit on in its control word $7280) AND the picture
 * those structures produce, five lines of sixteen digits, each digit
 * the four-bit colour selector of Table 4-5:
 *
 *                         0000154444510000
 *                         0001564444651000
 *                         0015676446765100
 *                         0001564444651000
 *                         0000154444510000
 *
 * "The highest numbered sprite (number 1, in this example) contributes
 * the highest order bits (leftmost) in the binary number" - so code4 =
 * odd_code << 2 | even_code, and Table 4-5 maps 0..15 to COLOR16..31
 * with 0 "Unused; yields transparent pixel".
 */
static const uint16_t k_att_even[5][2] = {   /* node00C6 SPRITE0: DATA, DATB */
    { 0x0C30u, 0x0000u },
    { 0x1818u, 0x0420u },
    { 0x342Cu, 0x0E70u },
    { 0x1818u, 0x0420u },
    { 0x0C30u, 0x0000u }
};
static const uint16_t k_att_odd[5][2] = {    /* node00C6 SPRITE1: DATA, DATB */
    { 0x07E0u, 0x0000u },
    { 0x0FF0u, 0x0000u },
    { 0x1FF8u, 0x0000u },
    { 0x0FF0u, 0x0000u },
    { 0x07E0u, 0x0000u }
};
static const char *const k_att_picture[5] = {
    "0000154444510000",
    "0001564444651000",
    "0015676446765100",
    "0001564444651000",
    "0000154444510000"
};

#define ATT_HSTART 192u

static void test_group2_attachment(void)
{
    am_display_line_t line;
    unsigned l;
    unsigned k;

    printf("test_group2_attachment\n");

    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)),
          "a machine stages with no playfield and every sprite group in front");
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, ATT_HSTART, 0, k_att_even[0][0], k_att_even[0][1]);
    arm_sprite(&g_m, 1u, ATT_HSTART, 1, k_att_odd[0][0], k_att_odd[0][1]);
    CHECK((g_m.chipset.spr_ctl[1] & SPRCTL_ATT) != 0u
              && (g_m.chipset.spr_ctl[0] & SPRCTL_ATT) == 0u,
          "the pair is attached the way node00C6 says - bit 7 of the ODD sprite's "
          "control word 2, $7280 against sprite 0's $7200");

    for (l = 0u; l < 5u; l++) {
        int picture_ok = 1;
        char msg[512];

        if (l > 0u) {
            if (!drive_to_hpos(&g_m, 5u)) {
                CHECK(0, "the beam reaches colour clock 5");
                continue;
            }
            feed_sprite(&g_m, 0u, k_att_even[l][0], k_att_even[l][1]);
            feed_sprite(&g_m, 1u, k_att_odd[l][0], k_att_odd[l][1]);
        }
        if (!finish_line(&g_m)) {
            CHECK(0, "the line completes");
            continue;
        }
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned digit = (unsigned)(k_att_picture[l][k] - '0');
            uint16_t want = (digit != 0u) ? C_SPR(digit) : C_BG;

            if (at(&line, ATT_HSTART + k) != want) {
                picture_ok = 0;
            }
        }
        (void)snprintf(msg, sizeof(msg),
                       "*** node00C6's PRINTED PICTURE, line %u of five, reproduced "
                       "digit for digit: \"%s\" - each digit is Table 4-5's four-bit "
                       "selector, code4 = odd << 2 | even, colour COLOR16 + code4, and "
                       "0 is transparent",
                       l + 1u, k_att_picture[l]);
        CHECK(picture_ok, msg);
    }

    /*
     * node00C6's REVERT SENTENCE, which is the same four-bit rule with
     * the absent partner's bits zero (convention C-DS3): "The color
     * selection for the lower numbered sprite will be from color
     * registers 17-19. The color selection for the higher numbered
     * sprite will be from color registers 20, 24, and 28."
     *
     * RENDERING, stated: D8.2 asks for "the odd sprite moved one line
     * down". At the register level that IS "on this line only one of
     * the two channels has non-zero data", which is what is driven
     * here - the vertical placement is R0412's DMA gate and this
     * release changes nothing about it.
     */
    {
        int lower_ok = 1;
        int higher_ok = 1;
        int saw17 = 0;
        int saw18 = 0;
        int saw19 = 0;
        int saw20 = 0;
        int saw24 = 0;
        int saw28 = 0;

        CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5 again");
        feed_sprite(&g_m, 0u, k_att_even[2][0], k_att_even[2][1]);
        feed_sprite(&g_m, 1u, 0x0000u, 0x0000u);
        CHECK(finish_line(&g_m), "and the line completes");
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned c = sprite_code(k_att_even[2][0], k_att_even[2][1], k);
            uint16_t want = (c != 0u) ? C_SPR(c) : C_BG;

            if (at(&line, ATT_HSTART + k) != want) {
                lower_ok = 0;
            }
            if (c == 1u) { saw17 = 1; }
            if (c == 2u) { saw18 = 1; }
            if (c == 3u) { saw19 = 1; }
        }
        CHECK(lower_ok && saw17 && saw18 && saw19,
              "*** with the ODD partner absent the attached pair reverts to the LOWER "
              "sprite's own three colours - COLOR17, COLOR18, COLOR19 - and all three "
              "appear. No overlap test exists in the model and none is needed: the "
              "four-bit rule with the partner's bits zero gives codes 1-3 exactly "
              "(node00C6's revert sentence, generalised by C-DS3; node00CE's \"only "
              "when their edges overlay one another\" is the same fact from the "
              "fifteen-colour side)");

        CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5 once more");
        feed_sprite(&g_m, 0u, 0x0000u, 0x0000u);
        feed_sprite(&g_m, 1u, k_att_even[2][0], k_att_even[2][1]);
        CHECK(finish_line(&g_m), "and that line completes");
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned c = sprite_code(k_att_even[2][0], k_att_even[2][1], k);
            uint16_t want = (c != 0u) ? C_SPR(4u * c) : C_BG;

            if (at(&line, ATT_HSTART + k) != want) {
                higher_ok = 0;
            }
            if (c == 1u) { saw20 = 1; }
            if (c == 2u) { saw24 = 1; }
            if (c == 3u) { saw28 = 1; }
        }
        CHECK(higher_ok && saw20 && saw24 && saw28,
              "*** and with the EVEN partner absent it reverts to \"color registers "
              "20, 24, and 28\" - codes 4, 8 and 12, the odd channel's two bits shifted "
              "up two places with zeros below. The odd channel is fed the manual's own "
              "EVEN-channel words here, and the reason is stated rather than hidden: "
              "node00C6's printed SPRITE1 has DATB = 0 on every line, so its own words "
              "could only ever produce register 20 and the sentence's other two "
              "registers would go untested");
    }
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 3 - FIXED INTER-SPRITE PRIORITY (D8.3)
 * ================================================================== *
 *
 * node0156, verbatim: "You cannot change the relative priorities of the
 * sprites. They will always appear on the screen with the lower-
 * numbered sprites appearing in front of (having higher screen
 * priority than) the higher-numbered sprites." Figure 4-11 is the
 * picture of it, and node00B7 supplies the transparent case: a 00 pixel
 * "shows the color of any other sprite or playfield that has lower
 * video priority".
 */
#define PRI_HSTART 100u

static void test_group3_priority(void)
{
    am_display_line_t line;
    unsigned k;
    int front_ok = 1;
    int hole_ok = 1;
    int seven_ok = 1;
    int presence_ok = 1;

    printf("test_group3_priority\n");

    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)), "a machine stages");
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    /* Sprite 0: solid for the first eight pixels, TRANSPARENT for the
     * last eight. Sprite 2 and sprite 7: solid for all sixteen. */
    arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0xFF00u, 0x0000u);
    arm_sprite(&g_m, 2u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
    arm_sprite(&g_m, 7u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    for (k = 0u; k < 8u; k++) {
        if (at(&line, PRI_HSTART + k) != C_SPR(1)) {
            front_ok = 0;
        }
    }
    for (k = 8u; k < 16u; k++) {
        if (at(&line, PRI_HSTART + k) != C_SPR(5)) {
            hole_ok = 0;
        }
    }
    for (k = 0u; k < 16u; k++) {
        if (spr_at(&line, PRI_HSTART + k) != (uint8_t)((k < 8u ? 0x01u : 0x00u)
                                                       | 0x04u | 0x80u)) {
            presence_ok = 0;
        }
    }
    CHECK(front_ok,
          "*** with sprites 0, 2 and 7 all present at the same sixteen positions, the "
          "LOWEST-NUMBERED one is displayed: COLOR17 = 16 + 4*0 + 1, sprite 0's own "
          "pair-0 register (Table 4-6). \"You cannot change the relative priorities of "
          "the sprites\" (node0156, Figure 4-11)");
    CHECK(hole_ok,
          "...and where sprite 0's code is 00 - TRANSPARENT, not black - the sprite "
          "BEHIND it shows through: COLOR21 = 16 + 4*1 + 1, sprite 2's pair-1 register. "
          "node00B7: a 00 pixel \"shows the color of any other sprite or playfield that "
          "has lower video priority\"");
    CHECK(presence_ok,
          "...while den_spr records ALL THREE channels at every position where each "
          "one's OWN code is non-zero - bit 0 only over sprite 0's solid half, bits 2 "
          "and 7 across all sixteen. Presence is not priority (C-DS4): R0429's "
          "collision logic needs the raw fact, and the winner is decided per period "
          "without consuming it");

    /* Sprite 7 alone: the same pixels, the pair-3 registers. */
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5 again");
    disarm_sprite(&g_m, 0u);
    disarm_sprite(&g_m, 2u);
    CHECK(finish_line(&g_m) && finish_line(&g_m), "and two lines complete");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        if (at(&line, PRI_HSTART + k) != C_SPR(13)) {
            seven_ok = 0;
        }
    }
    CHECK(seven_ok,
          "with 0 and 2 disarmed, sprite 7 shows on its own from COLOR29 = 16 + 4*3 + "
          "1 (Table 4-6's fourth pair) - it was never hidden by a rule about sprite 7, "
          "only by two sprites in front of it");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 4 - PLAYFIELD/SPRITE PLACEMENT (D8.4)
 * ================================================================== *
 *
 * Table 7-2's own rows are the rule: value v places the playfield in
 * front of the sprite groups numbered >= v ("000  PF1 SP01 SP23 SP45
 * SP67" ... "100  SP01 SP23 SP45 SP67 PF1"), so a sprite of group g is
 * in front of PFn iff g < PFnP. node0159's "Be careful" box adds that
 * for a NON-dual playfield the bits are PF2P2-0, not PF1P2-0.
 *
 * The worked case is node0159's own and it is CYCLIC: PF2PRI = 1,
 * PF2P = 010, PF1P = 000 gives "PF1 SP01 SP23 PF2 SP45 SP67 ...
 * playfield 2 is in front of playfield 1 in any area where they overlap
 * and where playfield 2 is NOT BLOCKED by sprites 0 through 3" -
 * Figure 7-3's sprite vanishing behind PF1 while crossing PF2.
 */
#define PF_H     40u                    /* the latch write's colour clock */
#define PF_FIRST PLAY_LORES(PF_H)       /* == 85: the word's first pixel  */

static void dual_words(uint16_t words[6], uint16_t plane1, uint16_t plane2)
{
    words[0] = plane1;
    words[1] = plane2;
    words[2] = 0u;
    words[3] = 0u;
    words[4] = 0u;
    words[5] = 0u;
}

static void test_group4_placement(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned g;
    unsigned v;
    unsigned k;

    printf("test_group4_placement\n");

    /* ---- node0159's worked case, WITHOUT the sprite first ---- */
    dual_words(words, 0xFF00u, 0x0FF0u);
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_DBLPF | BPU(2)), BPLCON2_OF(1, 2, 0)),
          "a dual-playfield machine stages with PF2PRI = 1, PF2P = 010, PF1P = 000");
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "a playfield word is serialized");
    {
        int base_ok = 1;

        for (k = 0u; k < 4u; k++) {   /* PF1 only        */
            if (at(&line, PF_FIRST + k) != C_PF1) { base_ok = 0; }
        }
        for (k = 4u; k < 8u; k++) {   /* both            */
            if (at(&line, PF_FIRST + k) != C_PF2) { base_ok = 0; }
        }
        for (k = 8u; k < 12u; k++) {  /* PF2 only        */
            if (at(&line, PF_FIRST + k) != C_PF2) { base_ok = 0; }
        }
        for (k = 12u; k < 16u; k++) { /* neither         */
            if (at(&line, PF_FIRST + k) != C_BG) { base_ok = 0; }
        }
        CHECK(base_ok,
              "with NO sprite armed the two playfields behave exactly as R0427 froze "
              "them: PF2PRI = 1 puts playfield 2 in front where they overlap, each "
              "shows alone where the other is transparent, and the background shows "
              "where both are (Figure 3-12) - the baseline the next assertion is "
              "measured against");
    }

    /* ---- the same line WITH sprite 0 over it ---- */
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFFFFu, 0x0000u);
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "the same word is serialized again");
    {
        int fig73_ok = 1;

        for (k = 0u; k < 8u; k++) {    /* PF1 present: it blocks the sprite */
            if (at(&line, PF_FIRST + k) != C_PF1) { fig73_ok = 0; }
        }
        for (k = 8u; k < 16u; k++) {   /* PF1 absent: the sprite wins       */
            if (at(&line, PF_FIRST + k) != C_SPR(1)) { fig73_ok = 0; }
        }
        CHECK(fig73_ok,
              "*** FIGURE 7-3, BRANCH BY BRANCH. Sprite group 0 against PF1P = 000 is "
              "NOT in front (0 < 0 is false) and against PF2P = 010 it IS (0 < 2), so: "
              "where only PF1 is present, PF1 shows; WHERE BOTH ARE PRESENT, PF1 SHOWS "
              "TOO - even though PF2PRI = 1 put playfield 2 in front of it a moment ago "
              "- because playfield 2 is blocked by the sprite and playfield 1 is not; "
              "where only PF2 is present the sprite flies over it; where neither is, "
              "the sprite shows over the background. Using R0427's COMBINED colour "
              "whenever any playfield beats the sprite would give COLOR09 in the "
              "overlap and is exactly the reading ADR-0038 D4 rejects");
    }
    {
        int code_ok = 1;

        for (k = 0u; k < 16u; k++) {
            uint8_t want = (uint8_t)(((k < 8u) ? 1u : 0u) | ((k >= 4u && k < 12u) ? 2u : 0u));

            if (code_at(&line, PF_FIRST + k) != want) {
                code_ok = 0;
            }
        }
        CHECK(code_ok,
              "...and den_code is UNTOUCHED by the merge: it still carries the six-bit "
              "PLANAR code of the playfield at every position, sprite or no sprite "
              "(ADR-0038 D5). Collision \"depends only on the actual bits present in "
              "the odd-numbered or even-numbered bitplanes\" (node015C), so R0429 needs "
              "the planar form and would be broken by a merge that overwrote it");
    }

    /* ---- Table 7-2, every value against every group ---- */
    dual_words(words, 0xFFFFu, 0x0000u);
    for (g = 0u; g < 4u; g++) {
        int table_ok = 1;
        char msg[512];

        for (v = 0u; v < 8u; v++) {
            int visible;

            if (!stage(&g_m, BPU(1), BPLCON2_OF(0, v, 0))
                    || !drive_to_hpos(&g_m, 5u)) {
                table_ok = 0;
                break;
            }
            arm_sprite(&g_m, 2u * g, PF_FIRST, 0, 0xFFFFu, 0x0000u);
            if (!probe_line(&g_m, words, PF_H, 1u, &line)) {
                table_ok = 0;
                break;
            }
            visible = (at(&line, PF_FIRST + 4u) == C_SPR(4u * g + 1u));
            if (visible != (g < v)) {
                table_ok = 0;
            }
            if (!visible && at(&line, PF_FIRST + 4u) != C_PF1) {
                table_ok = 0;
            }
        }
        (void)snprintf(msg, sizeof(msg),
                       "*** Table 7-2 for sprite GROUP %u over a present single "
                       "playfield: visible for exactly the placement values v > %u and "
                       "hidden behind COLOR01 for v <= %u - the one rule that admits "
                       "both of the table's end rows, \"000 PF1 SP01 SP23 SP45 SP67\" "
                       "and \"100 SP01 SP23 SP45 SP67 PF1\", is g < v",
                       g, g, g);
        CHECK(table_ok, msg);
    }

    /* ---- the "Be careful" box: single playfield reads PF2P ---- */
    CHECK(stage(&g_m, BPU(1), BPLCON2_OF(0, 0, 7)) && drive_to_hpos(&g_m, 5u),
          "a single-playfield machine stages with PF1P = 111 and PF2P = 000");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFFFFu, 0x0000u);
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "and a playfield word is serialized");
    CHECK(at(&line, PF_FIRST + 4u) == C_PF1,
          "*** in SINGLE playfield mode PF1P is not consulted at all: PF1P = 111 would "
          "put every sprite group in front, and the sprite is still hidden because "
          "PF2P = 000 is what decides. node0159's own box: \"PF2P2 - PF2P0, bits 5-3, "
          "are the priority bits for normal (non-dual) playfields\"");
    CHECK(stage(&g_m, BPU(1), BPLCON2_OF(0, 7, 0)) && drive_to_hpos(&g_m, 5u),
          "and with the two fields exchanged - PF2P = 111, PF1P = 000");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFFFFu, 0x0000u);
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "the same word is serialized");
    CHECK(at(&line, PF_FIRST + 4u) == C_SPR(1),
          "...the sprite is in front - the same two register fields, read the way the "
          "box says, give opposite answers");

    /* ---- BPLCON2 = 0, the reset value ---- */
    dual_words(words, 0xFF00u, 0x0000u);
    CHECK(stage(&g_m, BPU(1), 0x0000u) && drive_to_hpos(&g_m, 5u),
          "a machine stages with BPLCON2 at its RESET value 0");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFFFFu, 0x0000u);
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "and a half-filled word is serialized");
    {
        int reset_ok = 1;

        for (k = 0u; k < 8u; k++) {
            if (at(&line, PF_FIRST + k) != C_PF1) { reset_ok = 0; }
        }
        for (k = 8u; k < 16u; k++) {
            if (at(&line, PF_FIRST + k) != C_SPR(1)) { reset_ok = 0; }
        }
        CHECK(reset_ok,
              "an UNPROGRAMMED BPLCON2 hides an armed sprite behind every non-zero "
              "playfield pixel and shows it over the background: with v = 000 no sprite "
              "group is in front of the playfield, but CODE 0 IS ABSENT, NOT BEHIND "
              "(Table 3-17's background), so the sprite still appears wherever the "
              "playfield is transparent. This is why sprite_display.asm writes $0024 "
              "before it displays anything");
    }
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 5 - CLIPPING BY THE DISPLAY WINDOW (D8.5)
 * ================================================================== *
 *
 * node006F, verbatim: "Adjustment of display window size affects the
 * entire display area, including the border and the sprites, not just
 * the playfield. You cannot display objects outside of the defined
 * display window." node00B4: "sprites will be partially or totally
 * clipped if they pass across or beyond the boundaries of the display
 * window."
 *
 * The presence record does NOT follow the window (ADR-0038 D5, C-DS4):
 * it is the raw fact R0429 will decide the window question about.
 */
static int narrow_window(am_machine_t *m)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0xF4C1u);
    return finish_line(m);
}

static void test_group5_clipping(void)
{
    am_display_line_t line;
    unsigned k;
    int left_ok = 1;
    int right_ok = 1;
    int vertical_ok = 1;
    int presence_ok = 1;

    printf("test_group5_clipping\n");

    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && narrow_window(&g_m),
          "a machine stages with the standard window $2C81/$F4C1 - lores 129-448, "
          "lines 44-243");
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, 125u, 0, 0xFFFFu, 0x0000u);   /* straddles HSTART */
    arm_sprite(&g_m, 2u, 438u, 0, 0xFFFFu, 0x0000u);   /* straddles HSTOP  */
    CHECK(run_to_completed_line(&g_m, 100u), "and line 100 completes");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        uint16_t want = (125u + k >= WIN_FIRST) ? C_SPR(1) : C_BG;

        if (at(&line, 125u + k) != want) {
            left_ok = 0;
        }
        if ((spr_at(&line, 125u + k) & 0x01u) == 0u) {
            presence_ok = 0;
        }
        want = (438u + k <= WIN_LAST) ? C_SPR(5) : C_BG;
        if (at(&line, 438u + k) != want) {
            right_ok = 0;
        }
        if ((spr_at(&line, 438u + k) & 0x04u) == 0u) {
            presence_ok = 0;
        }
    }
    CHECK(left_ok,
          "*** a sprite straddling HSTART is CLIPPED, not shifted: HSTART 125 puts its "
          "sixteen pixels at 125-140, and only 129-140 are merged - the four to the "
          "left of the window show the border. The serializer is not stopped or "
          "delayed by the border; the merge simply does not happen there (F-DS7)");
    CHECK(right_ok,
          "...and the same at the other edge: HSTART 438 puts pixels at 438-453, of "
          "which 438-448 are inside the window that closes after 448 (DIWSTOP $C1 + "
          "256 = 449, exclusive) and 449-453 are border");
    CHECK(presence_ok,
          "...while den_spr records BOTH sprites at ALL THIRTY-TWO positions, clipped "
          "or not: presence is window-independent by ADR-0038 D5, so R0429's own Gate 0 "
          "decides what the window means for a collision rather than inheriting an "
          "answer this release had no source for (C-DS4)");

    CHECK(run_to_completed_line(&g_m, 300u), "a line beyond VSTOP completes");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        if (at(&line, 125u + k) != C_BG) {
            vertical_ok = 0;
        }
        if ((spr_at(&line, 125u + k) & 0x01u) == 0u) {
            vertical_ok = 0;
        }
    }
    CHECK(vertical_ok,
          "*** and on a line OUTSIDE the window's vertical extent the sprite is "
          "invisible while its converters keep running: nothing is merged anywhere on "
          "line 300, yet den_spr still carries bit 0 at 125-140. The vertical half of "
          "the window is the same bpl_vertical_open R0410 wrote and R0427 reused - one "
          "spelling, asserted structurally");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 6 - NO-DATA BEHAVIOUR AND MANUAL MODE (D8.6)
 * ================================================================== *
 *
 * node00BE, verbatim: "If sprite DMA is turned off while a sprite is
 * being displayed (that is, after VSTART but before VSTOP), the system
 * will continue to display the line of sprite data that was most
 * recently fetched. This causes a vertical bar to appear on the
 * screen." That is not a rule of its own - it is the CONSEQUENCE of
 * F-DS3's reload at every comparison while the channel stays armed,
 * and this group asserts it emerges rather than being implemented.
 *
 * node00C7 supplies manual mode: "You display sprites manually by
 * writing to the sprite data registers SPRxDATB and SPRxDATA, in that
 * order ... The data written will then be displayed on every line ...
 * If the data is unchanged, the result will be a vertical bar ... The
 * sprite can be terminated (\"disarmed\") by writing to the SPRxCTL
 * register. If you write to the SPRxPOS register, you can manually move
 * the sprite horizontally at any time."
 */
static void test_group6_no_data(void)
{
    am_display_line_t line;
    uint16_t data;
    uint16_t datb;
    unsigned k;
    unsigned v;

    printf("test_group6_no_data\n");

    /* ---- node00BE's vertical bar, on the real program's machine ---- */
    CHECK(load_listing(&g_m, k_spr_display, 141u) == AM_OK,
          "node02D2's program loads again");
    (void)run_listing(&g_m, 500000u);
    CHECK(run_to_completed_line(&g_m, 111u), "and the beam passes the ship's line 111");
    ship_words(111u, &data, &datb);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);   /* CLEAR, no SETCLR */
    CHECK((g_m.chipset.dmacon & DMACON_SPREN) == 0u,
          "sprite DMA is turned off mid-sprite - after VSTART, before VSTOP - by a "
          "DMACON write with SET/CLR clear");
    for (v = 150u; v <= 200u; v += 50u) {
        int bar_ok = 1;
        char msg[512];

        if (!run_to_completed_line(&g_m, (uint16_t)v)) {
            CHECK(0, "the machine reached the sampled line");
            continue;
        }
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned code = sprite_code(data, datb, k);
            uint16_t want = (code != 0u) ? den(&g_m)->colour[16u + code] : LIST_C01;

            if (at(&line, SHIP_HSTART + k) != want) {
                bar_ok = 0;
            }
        }
        (void)snprintf(msg, sizeof(msg),
                       "*** node00BE's VERTICAL BAR at line %u: the LAST LINE FETCHED "
                       "before the DMA stopped - line 111's own descriptor pair - is "
                       "still being displayed at HSTART 192, line after line, far below "
                       "VSTOP. Nothing in the model implements a bar: the channel stays "
                       "armed, so the comparator reloads the unchanged holding "
                       "registers at every line (F-DS3, F-DS8)", v);
        CHECK(bar_ok, msg);
    }
    chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 1u), 0x0000u);
    CHECK(run_to_completed_line(&g_m, 210u), "a SPRxCTL write, and a later line completes");
    line = line_of(&g_m);
    {
        int gone = 1;

        for (k = 0u; k < 16u; k++) {
            if (at(&line, SHIP_HSTART + k) != LIST_C01) {
                gone = 0;
            }
            if (spr_at(&line, SHIP_HSTART + k) != 0u) {
                gone = 0;
            }
        }
        CHECK(gone,
              "...and the bar ENDS at a SPRxCTL write: \"Writing to the SPRxCTL "
              "register disables the sprite\" (node0040), so the comparator never "
              "loads again and the converters, already empty, emit zeros");
    }

    /* ---- node00C7's manual mode, with no DMA at all ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)), "a machine stages with NO DMA");
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0xF0F0u, 0x00FFu);
    {
        int manual_ok = 1;

        for (v = 0u; v < 3u; v++) {
            if (!finish_line(&g_m)) {
                manual_ok = 0;
                break;
            }
            line = line_of(&g_m);
            for (k = 0u; k < 16u; k++) {
                unsigned code = sprite_code(0xF0F0u, 0x00FFu, k);
                uint16_t want = (code != 0u) ? C_SPR(code) : C_BG;

                if (at(&line, PRI_HSTART + k) != want) {
                    manual_ok = 0;
                }
            }
        }
        CHECK(manual_ok,
              "*** MANUAL MODE (node00C7): SPRxDATB then SPRxDATA written by the "
              "processor with sprite DMA off, and the same sixteen pixels appear on "
              "THREE CONSECUTIVE LINES at the position in SPRxPOS/SPRxCTL - \"If the "
              "data is unchanged, the result will be a vertical bar\". \"Sprites can be "
              "activated manually even when the sprite DMA is turned off\" (node00C8)");
    }
    CHECK(at(&line, PRI_HSTART + 16u) == C_BG,
          "...and the SEVENTEENTH pixel is transparent: the converter has \"transferred "
          "all 16 bits\" and its grounded shift-in emits zeros until the next load "
          "(F-DS3, Figure 4-13)");

    /* ---- node00C7's mid-line POS write ---- */
    CHECK(drive_to_hpos(&g_m, 60u), "the beam reaches colour clock 60 - lores 120, past "
                                    "the sprite's own sixteen pixels");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0POS, pos_word(0u, 200u));
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    {
        int twice_ok = 1;

        for (k = 0u; k < 16u; k++) {
            unsigned code = sprite_code(0xF0F0u, 0x00FFu, k);
            uint16_t want = (code != 0u) ? C_SPR(code) : C_BG;

            if (at(&line, PRI_HSTART + k) != want) { twice_ok = 0; }
            if (at(&line, 200u + k) != want) { twice_ok = 0; }
        }
        CHECK(twice_ok,
              "*** a SPRxPOS write at colour clock 60 moves the sprite \"at any time\" "
              "(node00C7) and the same sixteen pixels appear TWICE ON THIS LINE - once "
              "at the old HSTART 100, which the beam had already passed, and once at "
              "the new HSTART 200, which it had not. Nothing special-cases this: the "
              "comparator is an EQUALITY tested at every lores position (F-DS13) and a "
              "match reloads the converters whatever they were doing (C-DS2)");
    }
    CHECK(finish_line(&g_m), "the next line completes");
    line = line_of(&g_m);
    CHECK(at(&line, 200u) == C_SPR(sprite_code(0xF0F0u, 0x00FFu, 0u))
              && at(&line, PRI_HSTART) == C_BG,
          "...and from the NEXT line only the new position matches, because there is no "
          "state left anywhere that remembers the old one");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 7 - SERIALIZATION FACTS (D8.7)
 * ================================================================== *
 *
 * node00C8, verbatim: "The shift occurs once during each low resolution
 * pixel time and continues until all 16 bits have been transferred to
 * the display circuitry. The shifting and data output does not begin
 * again until the next time this converter is loaded from the data
 * registers." node00B5: "changing the resolution or interlace mode of
 * the playfield has no effect on the size or resolution of a sprite."
 */
static void test_group7_serialization(void)
{
    am_display_line_t line;
    unsigned k;
    unsigned mode;

    printf("test_group7_serialization\n");

    for (mode = 0u; mode < 2u; mode++) {
        uint16_t bplcon0 = (uint16_t)(BPU(0) | (mode ? BPLCON0_HIRES : 0u));
        int span_ok = 1;
        int pair_ok = 1;
        char msg[512];

        if (!stage(&g_m, bplcon0, BPLCON2_OF(0, 4, 4)) || !drive_to_hpos(&g_m, 5u)) {
            CHECK(0, "the machine stages");
            continue;
        }
        arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0xFFFFu, 0xFFFFu);
        if (!finish_line(&g_m)) {
            CHECK(0, "the line completes");
            continue;
        }
        line = line_of(&g_m);
        for (k = 0u; k < 16u; k++) {
            unsigned u = 2u * (PRI_HSTART + k);

            if (line.colour[u] != C_SPR(3) || line.colour[u + 1u] != C_SPR(3)) {
                span_ok = 0;
            }
            if (line.colour[u] != line.colour[u + 1u]) {
                pair_ok = 0;
            }
        }
        if (at(&line, PRI_HSTART - 1u) != C_BG || at(&line, PRI_HSTART + 16u) != C_BG) {
            span_ok = 0;
        }
        (void)snprintf(msg, sizeof(msg),
                       "*** with HIRES = %u the sprite still occupies EXACTLY SIXTEEN "
                       "LORES POSITIONS, each of them TWO IDENTICAL HIRES PERIODS, with "
                       "the position before and the seventeenth transparent: \"Sprite "
                       "size is based on a pixel that is 1/320th of a screen's width\" "
                       "and \"changing the resolution ... has no effect on the size or "
                       "resolution of a sprite\" (F-DS9, node00B5). The playfield "
                       "serializer shifts every period in hires; this one never does",
                       mode);
        CHECK(span_ok && pair_ok, msg);
    }

    /* ---- C-DS2: a match while shifting RELOADS ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages for the reload case");
    arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0x8000u, 0x0000u);
    CHECK(drive_to_hpos(&g_m, 51u), "the beam reaches colour clock 51 - lores 102/103, "
                                    "six pixels into the sprite's sixteen");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0POS, pos_word(0u, 106u));
    CHECK(finish_line(&g_m), "and the line completes");
    {
        int reload_ok = 1;

        line = line_of(&g_m);
        for (k = 100u; k <= 121u; k++) {
            uint16_t want = (k == 100u || k == 106u) ? C_SPR(1) : C_BG;

            if (at(&line, k) != want) {
                reload_ok = 0;
            }
        }
        CHECK(reload_ok,
              "*** convention C-DS2: a comparator match while the converter is STILL "
              "SHIFTING reloads it. The word $8000 has its only set bit in pixel 0, so "
              "the reload is visible as a SECOND leading pixel at the new position 106 "
              "while the first is still at 100 - six pixels into a sixteen-pixel run. "
              "node00C8 states the reload without qualifying it (\"does not begin again "
              "until the next time this converter is loaded\"); the trigger is a "
              "hardware trace of a POS rewrite mid-shift");
    }

    /* ---- F-DS13's equality: a position the beam has PASSED ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages for the passed-position case");
    arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0x8000u, 0x0000u);
    CHECK(drive_to_hpos(&g_m, 60u), "the beam reaches colour clock 60 - lores 120/121");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0POS, pos_word(0u, 110u));
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    CHECK(at(&line, PRI_HSTART) == C_SPR(1) && at(&line, 110u) == C_BG,
          "*** a SPRxPOS rewrite to a position the beam has ALREADY PASSED does nothing "
          "at all on this line - the comparison is an EQUALITY at one lores position "
          "per line and nothing re-tests a position behind the beam (F-DS13). READING, "
          "stated: D8.7's phrase \"a later position\" is read as \"a position the beam "
          "has already passed\", because a later position still AHEAD of the beam is "
          "exactly D8.6's re-match case, which group 6 asserts happens");
    CHECK(finish_line(&g_m), "the next line completes");
    line = line_of(&g_m);
    CHECK(at(&line, 110u) == C_SPR(1) && at(&line, PRI_HSTART) == C_BG,
          "...and it takes effect on the NEXT line, at 110 and only there");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 8 - THE COORDINATE AXIS (D8.8, convention C-DS1)
 * ================================================================== *
 *
 * THE ONE THING THREE GATE 2 ATTEMPTS MOVED. The sprite comparator and
 * the display-window comparator share ONE lores beam axis, offset 0:
 * HSTART h displays from lores position h, and DIWSTRT $81 opens the
 * window at lores 129. Chapter 4's "add 64" prose is a RECORDED OUTLIER
 * - the window register's value HALVED, added to an unhalved sprite
 * axis (node02D2's own comment on DIWSTRT says "Horizontal start * 2 in
 * low byte").
 *
 * The second oracle is node02D3's sprite_move.asm, driven the way that
 * program drives it: single BYTES into $25000 (VSTART), $25001 (the
 * POS byte SH8-1) and $25002 (VSTOP), on the real program's own sprite
 * structure. Its horizontal count runs the POS byte over 64...215 and
 * its vertical count runs VSTART over 44...238 with VSTOP = VSTART + 6,
 * "bounced around on the screen, changing direction whenever it reaches
 * an edge".
 */
static int run_to_frame_line(am_machine_t *m, uint32_t frame, uint16_t vpos)
{
    unsigned guard = 0u;

    while (guard < 3u * FRAME_LINES * LINE_CCK) {
        if (m->timing.frame == frame && m->timing.vpos == (uint16_t)(vpos + 1u)) {
            return 1;
        }
        if (m->timing.frame > frame) {
            return 0;
        }
        if (!elapse(m, 1u)) {
            return 0;
        }
        guard++;
    }
    return 0;
}

static void move_the_ship(am_machine_t *m, uint8_t vstart, uint8_t pos_byte,
                          uint8_t vstop)
{
    put_byte(m, SHIP_STRUCT + 0u, vstart);      /* MOVE.B d3,$25000 */
    put_byte(m, SHIP_STRUCT + 1u, pos_byte);    /* MOVE.B d2,$25001 */
    put_byte(m, SHIP_STRUCT + 2u, vstop);       /* MOVE.B d6,$25002 */
}

static void test_group8_axis(void)
{
    am_display_line_t line;
    unsigned k;

    printf("test_group8_axis\n");

    /* ---- HSTART 129 sits exactly on the window's first pixel ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && narrow_window(&g_m),
          "a machine stages with the standard window, lores 129-448");
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, 129u, 0, 0xFFFFu, 0x0000u);
    CHECK(run_to_completed_line(&g_m, 100u), "and line 100 completes");
    line = line_of(&g_m);
    {
        int aligned = (at(&line, 128u) == C_BG) && (at(&line, 129u) == C_SPR(1))
                      && (at(&line, 144u) == C_SPR(1)) && (at(&line, 145u) == C_BG);

        CHECK(aligned,
              "*** HSTART 129 puts the sprite's FIRST pixel exactly on lores 129 - the "
              "first pixel DIWSTRT $81 admits - and its sixteenth on 144, with 128 and "
              "145 border. The sprite comparator and the window comparator are reading "
              "ONE axis in ONE unit at offset 0 (C-DS1); under the withdrawn +65 of the "
              "Gate 1 draft this sprite would have started at 194");
    }

    /* ---- SH0 is one lores pixel ---- */
    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5 again");
    arm_sprite(&g_m, 0u, 128u, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m) && finish_line(&g_m), "and two lines complete");
    line = line_of(&g_m);
    CHECK(at(&line, 128u) == C_BG && at(&line, 129u) == C_SPR(1)
              && at(&line, 143u) == C_SPR(1) && at(&line, 144u) == C_BG,
          "*** clearing SH0 alone - the same POS byte 64, CTL bit 0 from 1 to 0 - moves "
          "the sprite ONE LORES PIXEL left, to 128-143, and the leftmost pixel is "
          "clipped by the window. node00A5 calls SH0 the \"140 ns increment\", which is "
          "one lores pixel (F-DS4), and the whole nine-bit HSTART is therefore in "
          "lores-pixel units");

    /* ---- node02D3's own limits, on node02D2's own structure ---- */
    CHECK(load_listing(&g_m, k_spr_display, 141u) == AM_OK,
          "node02D2's program loads for the second oracle");
    (void)run_listing(&g_m, 500000u);
    {
        uint32_t frame;
        uint16_t data;
        uint16_t datb;
        int left_ok = 1;
        int right_ok = 1;

        /* --- sprite_move.asm's LEFT limit: POS byte 64, VSTART 44 --- */
        CHECK(run_to_completed_line(&g_m, 300u), "the beam reaches the vertical blank");
        move_the_ship(&g_m, 44u, 64u, 50u);
        frame = g_m.timing.frame + 1u;
        CHECK(run_to_frame_line(&g_m, frame, 44u),
              "sprite_move.asm's leftmost position is written and the next field's line "
              "44 completes");
        line = line_of(&g_m);
        ship_words(SHIP_VSTART, &data, &datb);      /* the structure's FIRST pair */
        for (k = 0u; k < 16u; k++) {
            unsigned code = sprite_code(data, datb, k);
            uint16_t want;

            if (128u + k < WIN_FIRST) {
                want = LIST_C00;
            } else {
                want = (code != 0u) ? den(&g_m)->colour[16u + code] : LIST_C01;
            }
            if (at(&line, 128u + k) != want) {
                left_ok = 0;
            }
        }
        CHECK(line.vpos == 44u && left_ok
                  && (g_m.chipset.spr_pos[0] >> 8) == 44u
                  && (g_m.chipset.spr_ctl[0] >> 8) == 50u,
              "*** node02D3's LEFT LIMIT, measured: POS byte 64 gives HSTART 128, so "
              "the ship's sixteen pixels are at 128-143 and its LEFTMOST is the one "
              "position outside a window that opens at 129 - \"changing direction "
              "whenever it reaches an edge\". VSTART 44 lands it on the window's first "
              "line. Under a +65 offset it would sit at 193-208, sixty-four pixels "
              "INSIDE the window, and the program's own left bounce would mean nothing");

        /* --- and the RIGHT limit: POS byte 215, VSTART 238 --- */
        CHECK(run_to_completed_line(&g_m, 300u), "the beam reaches the vertical blank");
        move_the_ship(&g_m, 238u, 215u, 244u);
        frame = g_m.timing.frame + 1u;
        CHECK(run_to_frame_line(&g_m, frame, 242u),
              "sprite_move.asm's rightmost position is written and the next field's "
              "line 242 completes");
        line = line_of(&g_m);
        ship_words(SHIP_VSTART + 4u, &data, &datb);   /* the structure's FIFTH pair */
        for (k = 0u; k < 16u; k++) {
            unsigned code = sprite_code(data, datb, k);
            uint16_t want = (code != 0u) ? den(&g_m)->colour[16u + code] : LIST_C01;

            if (at(&line, 430u + k) != want) {
                right_ok = 0;
            }
        }
        if (at(&line, 446u) != LIST_C01 || at(&line, 447u) != LIST_C01
                || at(&line, 448u) != LIST_C01 || at(&line, 449u) != LIST_C00) {
            right_ok = 0;
        }
        CHECK(line.vpos == 242u && right_ok,
              "*** node02D3's RIGHT LIMIT, measured: POS byte 215 gives HSTART 430, so "
              "the sixteen pixels are at 430-445 and positions 446, 447 and 448 are "
              "still open playfield before the window closes after 448 - the ship "
              "bounces three positions short of the right edge and never leaves the "
              "line. Under +65 its pixels would be at 495-510, off a 454-position PAL "
              "line entirely, for the whole right half of every sweep");
        CHECK(run_to_frame_line(&g_m, frame, 244u), "and line 244 completes");
        line = line_of(&g_m);
        {
            int blank = 1;

            for (k = 0u; k < LINE_LORES; k++) {
                if (at(&line, k) != LIST_C00) {
                    blank = 0;
                }
            }
            CHECK(blank,
                  "*** THE VERTICAL CONTROL EXPERIMENT, which is why the horizontal "
                  "reading can be trusted: with VSTART 238 and VSTOP = VSTART + 6 the "
                  "ship's last occupied line is 243, and 243 is exactly the window's "
                  "last line (DIWSTOP $F4 -> 244, exclusive). The vertical axis "
                  "coincides with the register's beyond argument ($2C = 44 = line 44); "
                  "sprite_move.asm computes both limits with the same care, so only an "
                  "offset-0 horizontal axis makes them mean the same thing (Gate 2 "
                  "attempt 3 C7)");
        }
    }
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 9 - THE HAM HOLD FOLLOWS THE PLAYFIELD PATH (D8.9, C-DS9)
 * ================================================================== *
 *
 * ADR-0038 D4 OVERRIDES A LITERAL READING and says so. node008F's own
 * words are "the color of the pixel immediately to the left of this
 * pixel is duplicated and then modified", and read literally "the
 * color of the pixel" is the DISPLAYED, merged colour. The
 * discriminator is the same node's placement of the hold - "the value
 * in the color output circuitry is held", the circuitry that FOLLOWS
 * the bitplanes - together with Figure 4-13, which sends the sprite
 * converters "to video priority", DOWNSTREAM of the held value. The
 * literal reading would make a HAM picture change to the right of every
 * sprite, which no source describes.
 *
 * The word below is chosen so the modify chain is visible: planes 5 and
 * 6 give control code 01 (replace BLUE) at every pixel and planes 1-4
 * give data 15, 14, ... 0, so pixel k is (hold & $0FF0) | (15 - k) and
 * red and green NEVER change along the chain. COLOR00 is $0000, so the
 * whole run has red = green = 0 - unless the hold followed the merged
 * colour, in which case every pixel from the sprite's right edge on
 * would carry COLOR17's own red nibble.
 */
static void ham_words(uint16_t words[6])
{
    words[0] = 0xAAAAu;   /* plane 1 - data bit 0 */
    words[1] = 0xCCCCu;   /* plane 2 - data bit 1 */
    words[2] = 0xF0F0u;   /* plane 3 - data bit 2 */
    words[3] = 0xFF00u;   /* plane 4 - data bit 3 */
    words[4] = 0xFFFFu;   /* plane 5 - control bit 0 = 1 */
    words[5] = 0x0000u;   /* plane 6 - control bit 1 = 0 */
}

static void test_group9_ham_hold(void)
{
    am_display_line_t line;
    uint16_t words[6];
    uint16_t without[16];
    unsigned k;
    int chain_ok = 1;
    int same_ok = 1;
    int sprite_ok = 1;

    printf("test_group9_ham_hold\n");

    ham_words(words);
    CHECK(stage(&g_m, (uint16_t)(BPLCON0_HOMOD | BPU(6)), BPLCON2_OF(0, 4, 4)),
          "a HAM machine stages - HOMOD = 1, DBLPF = 0, HIRES = 0, BPU = 6, F-DN11's "
          "four conditions");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    CHECK(finish_line(&g_m), "one settling line passes");
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "a HAM word is serialized with NO "
                                                    "sprite armed");
    for (k = 0u; k < 16u; k++) {
        without[k] = at(&line, PF_FIRST + k);
        if (without[k] != (uint16_t)(15u - k)) {
            chain_ok = 0;
        }
    }
    CHECK(chain_ok,
          "the baseline HAM run is Table 3-19's blue-replace chain, pixel by pixel: "
          "control 01 at every pixel, data 15 down to 0, red and green held at COLOR00's "
          "zero all the way across");

    CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFF00u, 0x0000u);
    CHECK(probe_line(&g_m, words, PF_H, 1u, &line), "the same HAM word is serialized "
                                                    "with a sprite over its left half");
    for (k = 0u; k < 8u; k++) {
        if (at(&line, PF_FIRST + k) != C_SPR(1)) {
            sprite_ok = 0;
        }
    }
    for (k = 8u; k < 16u; k++) {
        if (at(&line, PF_FIRST + k) != without[k]) {
            same_ok = 0;
        }
        if ((at(&line, PF_FIRST + k) & 0x0FF0u) != 0u) {
            same_ok = 0;
        }
    }
    CHECK(sprite_ok, "the sprite covers the first eight HAM pixels and shows COLOR17");
    CHECK(same_ok,
          "*** convention C-DS9: THE PIXELS TO THE RIGHT OF THE SPRITE ARE EXACTLY WHAT "
          "THEY WOULD BE WITHOUT IT. den_hold follows the PLAYFIELD path's colour, not "
          "the merged one, so the modify chain runs underneath the sprite and comes out "
          "the other side unchanged - red and green still zero. Had the hold taken the "
          "merged colour, every pixel from position 93 on would carry COLOR17's own red "
          "nibble and a HAM picture would change to the right of every sprite. This "
          "overrides a LITERAL sentence of node008F and the override is what the "
          "hardware trigger in C-DS9's row is for");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 9a - THREE ONE-ASSERTION CASES (D8.9a)
 * ================================================================== */
static void test_group9a_three_cases(void)
{
    am_display_line_t line;
    uint16_t words[6];
    unsigned k;

    printf("test_group9a_three_cases\n");

    /* ---- (i) ATT in an EVEN channel's CTL is inert ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages");
    arm_sprite(&g_m, 0u, PRI_HSTART, 1, 0xFFFFu, 0x0000u);   /* ATT on the EVEN one */
    arm_sprite(&g_m, 1u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    CHECK(at(&line, PRI_HSTART) == C_SPR(1) && (g_m.chipset.spr_ctl[0] & SPRCTL_ATT) != 0u,
          "*** ATT set in an EVEN channel's control word has NO EFFECT: bit 7 is stored "
          "in spr_ctl[0] and read by nobody, so the pair stays unattached and sprite 0 "
          "shows its own COLOR17 rather than the four-bit code 0101 = COLOR21 an "
          "attachment would give. \"Attachment is in effect only when the ATTACH bit ... "
          "is set to 1 in the data structure for the ODD-numbered sprite\" (node00C6); "
          "node003F's bit map says the same in one word, \"odd sprites\"");

    /* ---- (ii) den_spr carries each channel's OWN bit under attach ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages for the attached presence case");
    arm_sprite(&g_m, 0u, PF_FIRST, 0, 0xFF00u, 0x0000u);
    arm_sprite(&g_m, 1u, PF_FIRST, 1, 0x00FFu, 0x0000u);
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    {
        int split_ok = 1;

        for (k = 0u; k < 8u; k++) {
            if (spr_at(&line, PF_FIRST + k) != 0x01u) { split_ok = 0; }
            if (at(&line, PF_FIRST + k) != C_SPR(1)) { split_ok = 0; }
        }
        for (k = 8u; k < 16u; k++) {
            if (spr_at(&line, PF_FIRST + k) != 0x02u) { split_ok = 0; }
            if (at(&line, PF_FIRST + k) != C_SPR(4)) { split_ok = 0; }
        }
        CHECK(split_ok,
              "*** under ATTACHMENT den_spr still carries EACH CHANNEL'S OWN presence "
              "bit (C-DS4): bit 0 alone where only the even channel's bits are set, bit "
              "1 alone where only the odd channel's are - while the DISPLAYED colour is "
              "the pair's four-bit code, COLOR17 and COLOR20. Presence by pair, ORed, "
              "would forclose CLXCON's own ENSPx choice (\"Enable sprite 1 (ORed with "
              "sprite 0)\"), which is R0429's to make");
    }

    /* ---- (iii) a Copper MOVE to BPLCON2 takes effect at its own clock ---- */
    CHECK(stage(&g_m, BPU(1), 0x0000u), "a machine stages with BPLCON2 = 0");
    put(&g_m, COPPER_LIST + 0u, (uint16_t)((100u << 8) | 0x0035u));  /* WAIT 100,$34 */
    put(&g_m, COPPER_LIST + 2u, 0xFFFEu);
    put(&g_m, COPPER_LIST + 4u, OFF_BPLCON2);
    put(&g_m, COPPER_LIST + 6u, BPLCON2_OF(0, 4, 4));
    put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
    put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
    CHECK(run_to_completed_line(&g_m, 99u), "and the beam reaches line 100");
    words[0] = 0xFFFFu; words[1] = 0u; words[2] = 0u;
    words[3] = 0u; words[4] = 0u; words[5] = 0u;
    {
        unsigned h;
        uint16_t change_at = 0u;
        int seen = 0;
        int before_ok = 1;
        int after_ok = 1;

        CHECK(drive_to_hpos(&g_m, 5u), "the beam reaches colour clock 5 of line 100");
        arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
        for (h = 6u; h < LINE_CCK; h++) {
            (void)elapse(&g_m, 1u);
            if (h == PF_H || h == PF_H + 8u || h == PF_H + 16u) {
                load_latches(&g_m, words);
            }
            if (!seen && den(&g_m)->bplcon2 != 0u) {
                seen = 1;
                change_at = g_m.timing.hpos;
            }
        }
        CHECK(seen && change_at > 50u && change_at < 58u,
              "the Copper's MOVE to BPLCON2 lands on line 100 at a colour clock the "
              "test OBSERVES - no prediction of Copper timing enters the oracle - and "
              "it lands inside the sprite's own sixteen pixels, which is what makes the "
              "next assertion mean anything");
        CHECK(finish_line(&g_m), "and the line completes");
        line = line_of(&g_m);
        for (k = PRI_HSTART; k < 2u * (unsigned)change_at; k++) {
            if (at(&line, k) != C_PF1) { before_ok = 0; }
        }
        for (k = 2u * (unsigned)change_at; k < PRI_HSTART + 16u; k++) {
            if (at(&line, k) != C_SPR(1)) { after_ok = 0; }
        }
        CHECK(before_ok && after_ok,
              "*** a Copper MOVE to BPLCON2 at colour clock w changes the PLACEMENT "
              "from period 4w - lores position 2w - onward and not one pixel before: "
              "the same sprite is behind the playfield to the left of that position and "
              "in front of it to the right, on one line. cop_tick runs before den_tick "
              "(ADR-0038 D6), so \"a Copper MOVE at N is seen at N\" holds for the "
              "priority registers exactly as it does for the palette (C-DS5, C-DS8)");
    }
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 9b - CROSSING THE LINE'S END (D8.9b, convention C-DS7)
 * ================================================================== *
 *
 * node00C8's "continues until all 16 bits have been transferred" is
 * UNCONDITIONAL and no source mentions a line-end clamp, so the
 * converters are not reset at hpos 0 - exactly R0427's own boundary
 * rule ("Nothing else resets: serializers keep draining"). A PAL line
 * has 227 colour clocks = 454 LORES POSITIONS, 0..453, so a sprite
 * matched at 450 has four pixels left on this line and twelve on the
 * next.
 */
static void test_group9b_line_end(void)
{
    am_display_line_t line;
    uint16_t head[4];
    uint8_t head_spr[4];
    unsigned k;
    int head_ok = 1;
    int tail_ok = 1;

    printf("test_group9b_line_end\n");

    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages with the window wide open to lores 511");
    arm_sprite(&g_m, 0u, 450u, 0, 0xFFFFu, 0x0000u);
    CHECK(finish_line(&g_m) && finish_line(&g_m), "and two lines complete, so the "
                                                  "crossing is in its steady state");
    line = line_of(&g_m);
    for (k = 0u; k < 4u; k++) {
        head[k] = at(&line, 450u + k);
        head_spr[k] = spr_at(&line, 450u + k);
        if (head[k] != C_SPR(1) || head_spr[k] != 0x01u) {
            head_ok = 0;
        }
    }
    CHECK(line.units == 908u && head_ok,
          "*** a sprite matched at lores 450 emits its first FOUR pixels at the end of "
          "line N - positions 450, 451, 452, 453, the last a PAL line has - with "
          "presence recorded on all four");
    CHECK(finish_line(&g_m), "the next line completes");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        uint16_t want = (k < 12u) ? C_SPR(1) : C_BG;
        uint8_t want_p = (k < 12u) ? 0x01u : 0x00u;

        if (at(&line, k) != want || spr_at(&line, k) != want_p) {
            tail_ok = 0;
        }
    }
    CHECK(tail_ok,
          "*** ...and the REMAINING TWELVE at positions 0-11 of line N + 1, with "
          "position 12 clear: the converter is not reset at the line boundary and no "
          "clamp exists anywhere in the model (convention C-DS7). The Gate 1 draft's "
          "row said \"cut\" and D3 never implemented one; Gate 2 attempt 2's B2 "
          "replaced the row with the mechanism this assertion measures");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 9c - A CTL WRITE MID-SHIFT (D8.9c, convention C-DS10)
 * ================================================================== *
 *
 * Figure 4-13 wires the ARM latch's RESET into the AND that gates the
 * LOAD, not into the converters. node00C8's prose - "This prevents the
 * system from sending any output from the data registers to the serial
 * converter or to the screen" - reads the other way and is the RECORDED
 * OUTLIER: a block diagram over a gloss (Gate 2 attempt 3 C5).
 */
static void test_group9c_ctl_midshift(void)
{
    am_display_line_t line;
    unsigned k;
    int rest_ok = 1;
    int next_ok = 1;

    printf("test_group9c_ctl_midshift\n");

    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages");
    arm_sprite(&g_m, 0u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
    CHECK(drive_to_hpos(&g_m, 54u), "the beam reaches colour clock 54 - lores 108/109, "
                                    "nine pixels into the sprite's sixteen");
    chip_write(&g_m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 1u),
               ctl_word(0u, PRI_HSTART, 0));
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(den(&g_m)->spr_armed[0] == 0u,
          "the SPRxCTL write disarms the channel at once - R0412's own write semantics, "
          "unchanged by this release");
    CHECK(finish_line(&g_m), "and the line completes");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        if (at(&line, PRI_HSTART + k) != C_SPR(1)) {
            rest_ok = 0;
        }
    }
    CHECK(rest_ok,
          "*** convention C-DS10: a CTL write in the MIDDLE of a sprite's sixteen "
          "pixels stops further LOADS and lets the current sixteen bits FINISH - all "
          "sixteen positions still carry COLOR17 on this line. Figure 4-13's ARM latch "
          "reset gates only the load L; node00C8's \"or to the screen\" would have cut "
          "the run at position 110 and is the recorded outlier, with its own hardware "
          "trigger");
    CHECK(finish_line(&g_m), "the next line completes");
    line = line_of(&g_m);
    for (k = 0u; k < 16u; k++) {
        if (at(&line, PRI_HSTART + k) != C_BG || spr_at(&line, PRI_HSTART + k) != 0u) {
            next_ok = 0;
        }
    }
    CHECK(next_ok,
          "...and NOTHING on the next line: the comparator is disabled, so it never "
          "loads again, and a converter that has transferred all sixteen bits emits "
          "zeros (F-DS3's grounded shift-in)");
    CHECK(g_pair_ok, "and every lores position read in this group was two identical "
                     "hires periods");
}

/* ================================================================== *
 * GROUP 10 - INVARIANCE (D8.10)
 * ================================================================== *
 *
 * D8's own words: "every pre-R0428 suite green and unmodified,
 * test_denise_playfield.c included; with no sprite armed the Display
 * Representation is byte-identical to R0427's for the three listings;
 * two machines byte-identical after a PAL frame with sprites, display
 * and Copper live."
 *
 * R0431 CORRECTS THE MIDDLE CLAUSE (ADR-0040 D6): it holds for the two
 * NON-INTERLACED listings, and for the hires listing ON SHORT FIELDS.
 * node02CD's hires listing writes BPLCON0 $9204 - LACE included - and
 * since R0431 that bit reaches the master clock, so its fields
 * alternate and its long fields show the picture one bitplane line
 * earlier ($20000 instead of $20050). THIS SUITE'S OWN HIRES CHECKS ARE
 * FIELD-INDEPENDENT AND STAY EXACTLY AS WRITTEN: `no_sprite_anywhere`
 * holds on either arm - no channel is armed in either - and line 100 is
 * reachable in a field of either length.
 *
 * The first clause is `verify`'s: test_denise_playfield.c is UNMODIFIED
 * by this release and its own 154 checks re-assert R0427's three
 * pictures against this release's code - which IS the byte-identity
 * comparison, performed by the frozen suite's own oracles.
 *
 * The second clause is asserted here in the form that PROVES it rather
 * than re-deriving three oracles: for each of the three listings, no
 * channel is ever armed, every converter is empty and den_spr is zero
 * at every period - and with every spr_out zero den_sprites finds no
 * present object, returns the playfield rgb unchanged and writes a zero
 * presence byte, so every entry of den_line is exactly what R0427 wrote
 * there. The lores listing additionally has its WHOLE published line
 * checked against the manual's own $FF00 stripe pattern.
 *
 * The three listings' words are the same arrays test_denise_playfield.c
 * carries, assembled from node02CC / node02CD / node02D1 by the R0427
 * procedure; they are copied rather than shared because a test file
 * that #includes another test file's data would couple two suites'
 * lifetimes for nothing.
 */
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

static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    return (am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)
        && memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) == 0
        && memcmp(&a->timing, &b->timing, sizeof(a->timing)) == 0;
}

/* Every sprite serializer empty and every presence bit clear: with
 * spr_out all zero den_sprites cannot find a present object, so it
 * returns the playfield colour it was handed and writes a zero presence
 * byte at every period. */
static int no_sprite_anywhere(const am_machine_t *m, const am_display_line_t *l)
{
    unsigned n;
    unsigned u;

    for (n = 0u; n < 8u; n++) {
        if (m->denise.spr_armed[n] != 0u || m->denise.spr_out[n] != 0u
                || m->denise.spr_sr_left[n] != 0u
                || m->denise.spr_sr_a[n] != 0u || m->denise.spr_sr_b[n] != 0u) {
            return 0;
        }
    }
    if (l->sprites == NULL) {
        return 0;
    }
    for (u = 0u; u < (unsigned)l->units; u++) {
        if (l->sprites[u] != 0u) {
            return 0;
        }
    }
    return 1;
}

static void test_group10_invariance(void)
{
    am_display_line_t line;
    unsigned i;

    printf("test_group10_invariance\n");

    /* ---- node02CC, and its whole published line ---- */
    CHECK(load_listing(&g_m, k_lores, 68u) == AM_OK, "node02CC's lores_playfield.asm loads");
    (void)run_listing(&g_m, 200000u);
    CHECK(run_to_completed_line(&g_m, 100u), "and line 100 completes");
    line = line_of(&g_m);
    {
        int whole_ok = (line.units == 908u);

        for (i = 0u; i < 320u; i++) {
            unsigned u = 2u * (129u + i);
            uint16_t want = ((i % 16u) < 8u) ? 0x0FF0u : 0x0F00u;

            if (line.colour[u] != want || line.colour[u + 1u] != want) {
                whole_ok = 0;
            }
        }
        for (i = 0u; i < 258u; i++) {
            if (line.colour[i] != 0x0F00u) { whole_ok = 0; }
        }
        for (i = 2u * 449u; i < (unsigned)line.units; i++) {
            if (line.colour[i] != 0x0F00u) { whole_ok = 0; }
        }
        CHECK(whole_ok,
              "*** node02CC's picture is UNCHANGED, all 908 periods of it: lores 129-448 "
              "alternate eight COLOR01 and eight COLOR00 from $FF00 serialized MSB "
              "first, and everything outside is COLOR00. This is R0427's own frozen "
              "oracle, re-run against a Denise that now has a sprite merge in the "
              "middle of it");
        CHECK(no_sprite_anywhere(&g_m, &line),
              "...and no channel is armed, every converter is empty and den_spr is zero "
              "at every one of the 908 periods - so den_sprites found no present object "
              "and returned the playfield colour unchanged at every period, which is "
              "what makes the line byte-identical to R0427's rather than merely equal "
              "where the test looked");
    }

    /* ---- node02D1's HAM listing ---- */
    CHECK(load_listing(&g_m, k_ham, 123u) == AM_OK, "node02D1's HAM_playfield.asm loads");
    (void)run_listing(&g_m, 500000u);
    CHECK(run_to_completed_line(&g_m, 100u), "and its line 100 completes");
    line = line_of(&g_m);
    CHECK(no_sprite_anywhere(&g_m, &line),
          "the HAM listing's line likewise carries no sprite state and no presence bit "
          "- the case that matters most for C-DS9, because HAM is the one mode whose "
          "colours depend on the previous pixel's: with no sprite armed the playfield "
          "path and the emitted line are the same sequence, exactly as they were at "
          "R0427");

    /* ---- node02CD's hires listing, which never returns ---- */
    CHECK(load_listing(&g_m, k_hires, 103u) == AM_OK, "node02CD's hires_playfield.asm loads");
    {
        unsigned steps = 0u;

        while (g_m.chipset.dmacon == 0u && steps < 2000000u) {
            if (am_machine_step(&g_m) != AM_OK) {
                break;
            }
            steps++;
        }
        CHECK(g_m.chipset.dmacon != 0u, "...and reaches its own DMACON write");
    }
    CHECK(step_to_completed_line(&g_m, 100u, 4000000u), "and a displayed line completes");
    line = line_of(&g_m);
    CHECK(no_sprite_anywhere(&g_m, &line),
          "and the hires listing's line the same - the third of D8.10's three listings, "
          "sampled while its own VLOOP runs");

    /* ---- two machines, byte-identical after a PAL frame ---- */
    CHECK(load_listing(&g_a, k_spr_display, 141u) == AM_OK, "machine A loads node02D2");
    CHECK(load_listing(&g_b, k_spr_display, 141u) == AM_OK, "machine B loads node02D2");
    (void)run_listing(&g_a, 500000u);
    (void)run_listing(&g_b, 500000u);
    CHECK(run_to_completed_line(&g_a, 250u) && run_to_completed_line(&g_b, 250u),
          "and both run a quarter of a million colour clocks with sprite DMA, bitplane "
          "DMA and the Copper all live");
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** two machines that ran the same program are BYTE-IDENTICAL across the "
          "whole chipset, CPU and timing - the 1,872 bytes this release adds included. "
          "Every scalar the sprite path keeps is inside am_chipset_t, none of it is "
          "allocated and none of it is a pointer, so the seventeen cross-instance memcmp "
          "suites cover the new state for nothing (ADR-0038 D1)");

    /* ---- reset ---- */
    CHECK(compose(&g_m) == AM_OK && am_machine_reset(&g_m) == AM_OK, "a machine resets");
    {
        int zeroed = 1;
        unsigned n;
        unsigned b;

        for (n = 0u; n < 8u; n++) {
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
            if (den(&g_m)->spr_sr_a[n] != 0u || den(&g_m)->spr_sr_b[n] != 0u
                    || den(&g_m)->spr_sr_left[n] != 0u || den(&g_m)->spr_out[n] != 0u) {
                zeroed = 0;
            }
        }
        for (b = 0u; b < 2u; b++) {
            for (i = 0u; i < AM_CHIPSET_DEN_LINE_PERIODS; i++) {
                if (den(&g_m)->den_spr[b][i] != 0u) {
                    zeroed = 0;
                }
            }
        }
        CHECK(zeroed,
              "every ADR-0038 D1 field is ZERO after am_machine_reset - the four sprite "
              "arrays and both 912-entry presence buffers. am_chipset_reset may not "
              "memset the struct, so each is assigned by name; "
              "tests/check_denise_structure.sh asserts the SPELLING, this asserts the "
              "RESULT");
        CHECK(den(&g_m)->den_units == 80u,
              "...and den_units is still 80, R0427's own inherited figure: reset "
              "performs twenty colour clocks and enter_one_cck ticks the timing before "
              "the chipset, so those are hpos 1-20. This release did not disturb it");
    }
}

/* ================================================================== *
 * GROUP 11 - THE STRUCTURAL FACTS' RUNTIME CONSEQUENCES (D8.11)
 * ================================================================== *
 *
 * D8 obligation 11 is tests/check_denise_structure.sh: spr_tick <
 * den_tick < blt_tick; den_sprites at one site; every D1 scalar reset;
 * the den_spr bound. Those are properties of where code SITS and are
 * checked by grep on the source. What a running machine CAN assert is
 * the consequence of each, and that is this group.
 */
static void test_group11_structural(void)
{
    am_display_line_t line;
    unsigned guard;
    int bound_ok = 1;

    printf("test_group11_structural\n");

    /* ---- the den_spr bound, over a whole PAL frame ---- */
    CHECK(stage(&g_m, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_m, 5u),
          "a machine stages with a sprite armed");
    arm_sprite(&g_m, 0u, 450u, 0, 0xFFFFu, 0xFFFFu);
    for (guard = 0u; guard < FRAME_LINES * LINE_CCK; guard++) {
        if (!elapse(&g_m, 1u)) {
            bound_ok = 0;
            break;
        }
        den_sync(&g_m);   /* R0446 (ADR-0054 D4): the bound is read at EVERY
                           * clock, so the sync is per clock too */
        if (den(&g_m)->den_units > AM_CHIPSET_DEN_LINE_PERIODS) {
            bound_ok = 0;
        }
    }
    CHECK(bound_ok,
          "den_units stays within AM_CHIPSET_DEN_LINE_PERIODS at every colour clock of "
          "a whole PAL frame with a sprite crossing the line boundary on every line - "
          "the same guard now bounds three buffers instead of two, and the sprite path "
          "adds no way to reach it");

    /* ---- the accessor publishes three pointers into ONE buffer ---- */
    line = line_of(&g_m);
    CHECK(line.colour != NULL && line.code != NULL && line.sprites != NULL
              && line.units > 0u,
          "*** am_chipset_display_line hands back THREE borrowed pointers now - colour, "
          "planar code and sprite presence - all into the buffer den_tick is NOT "
          "writing, all valid until the machine's next line boundary (ADR-0037 D5's "
          "lifetime contract C-DN8, extended to the third buffer by ADR-0038 D5). The "
          "accessor recomputes nothing: it hands back what den_tick recorded");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    /* R0518 (ADR-0066 D3; Amends ADR-0037 D5): the row is a COPY in the ring,
     * taken at the line's close, not a pointer into Denise's buffers - so the
     * assertion is on content: it is the COMPLETED line's presence. */
    CHECK(line.units > 0u
              && memcmp(line.sprites, &den(&g_m)->den_spr[den(&g_m)->den_cur ^ 1u][0], line.units) == 0,
          "...and `sprites` carries den_spr[den_cur ^ 1]'s content - the COMPLETED "
          "line, not the one being built (R0518: a ring copy, ADR-0066 D3)");

    /* ---- collision is CLAIMED at R0429 (ADR-0039 D2) ---- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(bus_write16(&g_m, REG_CLXCON, 0x1234u) == AM_OK
              && den(&g_m)->clxcon == 0x1234u
              /* R0518 (Manifest v2.1 Sec 17.6, ADR-0066 D4): the continuous bit
               * the reset clocks produced enters CLXDAT at the barrier closing
               * the following line, not at its clock - so a read before any
               * barrier returns 0. The publication itself is R0518's own
               * test_denise_process T3; the Reference's per-clock value stays
               * this suite's on reference/ (test_denise_collisions). */
              && bus_read16(&g_m, REG_CLXDAT) == 0x0000u
              && g_m.chipset.clxdat == 0x0000u,
          "CLXCON $098 and CLXDAT $00E are R0429's, and this check is the CLAIM "
          "CORRECTION ADR-0039 D5 prescribes: a write to $098 lands whole in clxcon, "
          "and a read of $00E before the first barrier returns 0 (R0518: the continuous "
          "bit is published at the barrier, Manifest v2.1 Sec 17.6). "
          "R0428 recorded den_spr and den_code for a release that has now arrived and "
          "consumes the period's values directly (ADR-0039 D1's C6)");

    /* ---- the bus path reaches the same registers the helpers use ---- */
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(bus_write16(&g_m, REG_SPRDATA(3), 0xBEEFu) == AM_OK
              && den(&g_m)->spr_data[3] == 0xBEEFu
              && den(&g_m)->spr_armed[3] == 1u,
          "a CPU write to $DFF144 + 8*3 lands in spr_data[3] and ARMS channel 3 - the "
          "select arithmetic this suite's helpers use is checked against node0060's own "
          "address table rather than assumed (F-DS1, node0040: \"Writing to the A buffer "
          "enables (arms) the sprite\")");
    den_sync(&g_m);   /* R0446 (ADR-0054 D4): a direct read of Denise state */
    CHECK(bus_write16(&g_m, REG_SPRCTL(3), 0x0000u) == AM_OK
              && den(&g_m)->spr_armed[3] == 0u,
          "...and a write to SPRxCTL disarms it again");

    /* ---- SRC-3 is stored and consumed by nobody ---- */
    {
        int same;

        CHECK(stage(&g_a, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_a, 5u),
              "machine A stages");
        CHECK(stage(&g_b, BPU(0), BPLCON2_OF(0, 4, 4)) && drive_to_hpos(&g_b, 5u),
              "machine B stages");
        chip_write(&g_a, AM_CHIPSET_CUSTOM_SPR0POS, pos_word(0u, PRI_HSTART));
        chip_write(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 1u),
                   (uint16_t)(ctl_word(0u, PRI_HSTART, 0) | 0x0008u));   /* SRC-3 set */
        chip_write(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 3u), 0x0000u);
        chip_write(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 2u), 0xFFFFu);
        arm_sprite(&g_b, 0u, PRI_HSTART, 0, 0xFFFFu, 0x0000u);
        (void)finish_line(&g_a);
        (void)finish_line(&g_b);
        den_sync(&g_a);   /* R0446 (ADR-0054 D4): both instances, before
                           * their line buffers are compared */
        den_sync(&g_b);
        same = memcmp(&den(&g_a)->den_line[0][0], &den(&g_b)->den_line[0][0],
                      sizeof(den(&g_a)->den_line)) == 0
               && memcmp(&den(&g_a)->den_spr[0][0], &den(&g_b)->den_spr[0][0],
                         sizeof(den(&g_a)->den_spr)) == 0;
        CHECK(same && (g_a.chipset.spr_ctl[0] & 0x0008u) != 0u
                  && (g_b.chipset.spr_ctl[0] & 0x0008u) == 0u,
              "SPRxCTL BIT 3 (SRC-3) is stored WHOLE and consumed by nothing: two "
              "machines differing only in that bit produce identical line buffers and "
              "identical presence buffers. Chapter 4 prints the reserved span as bits "
              "6-3 and Appendix A prints \"06-04\"; Appendix C explains the gap - bit 3 "
              "is ECS's SHSH0 - and Roadmap Sec 12 puts ECS out of scope, so the row "
              "stays recorded rather than decided (F-DS12)");
    }

    CHECK(1, "the SOURCE-level facts of D8 obligation 11 - spr_tick < den_tick < "
             "blt_tick by name, den_sprites called from exactly one site, den_hold "
             "assigned from the PLAYFIELD colour at exactly one site, every D1 reset "
             "line, and the den_spr bound - are asserted by "
             "tests/check_denise_structure.sh, which runs in `verify` beside this file");
}

int main(void)
{
    printf("R0428 Denise sprites - host-side validation (ADR-0038 D8's fourteen "
           "obligations)\n\n");

    test_group1_listing();
    test_group2_attachment();
    test_group3_priority();
    test_group4_placement();
    test_group5_clipping();
    test_group6_no_data();
    test_group7_serialization();
    test_group8_axis();
    test_group9_ham_hold();
    test_group9a_three_cases();
    test_group9b_line_end();
    test_group9c_ctl_midshift();
    test_group10_invariance();
    test_group11_structural();

    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "PASS" : "FAIL", g_failures);
    return g_failures == 0 ? 0 : 1;
}
