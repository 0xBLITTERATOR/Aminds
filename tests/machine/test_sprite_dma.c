/*
 * test_sprite_dma.c
 *
 * Host-Side Automated Validation for R0412 - Custom Chipset: SPRITE DMA
 * (ADR-0028 revision 3, Accepted subject to ratification after a failed
 * Gate 2, a re-attempt that passed with eleven conditions, and an
 * independent BLIND second review that concurred with eleven notes).
 * Same tiny, dependency-free [PASS]/[FAIL] style as every other test
 * file here.
 *
 * The NINE groups below are the nine
 * releases/R0412_Sprite_DMA/docs/sprite_dma_design.md Sec 6 names, in
 * its order, and specification S-5
 * (releases/R0412_Sprite_DMA/specs/sprite_dma_implementation.md) makes
 * that list binding.
 *
 * WHAT IS UNDER TEST. The sprite channels are the machine's first
 * FIXED-GRID DMA client, so unlike the Copper the subject is not a
 * program: it is eight small state machines bound to sixteen frozen
 * colour-clock positions. Every assertion below is about one of
 *
 *   WHICH colour clock a channel acts on   (the $19+4n / $1B+4n map,
 *                                           asserted against R0395's
 *                                           own frozen slot classes)
 *   WHAT a fetched word becomes            (POS, CTL, DATA or DATB,
 *                                           through the ONE write path)
 *   WHEN the state machine moves           (the beam comparisons, at
 *                                           the channel's own slots)
 *   WHERE the pointer ends up              (two bytes per SUCCESSFUL
 *                                           fetch, and not one more)
 *   and WHO was denied                     (nobody, by construction -
 *                                           the slots are odd)
 *
 * THE ORACLE IS THE MANUAL'S OWN WORKED SPRITE, AND THAT IS THE POINT.
 * Revision 1 of ADR-0028 shipped a state machine whose transitions did
 * not follow from its own conditions in three reachable cases, and a
 * slot formula that put sprites 4-7 outside the frozen region. So
 * group 3 here is built from the printed structure in F-SP10 - the
 * spaceship at V=65,H=128, control words $6D60,$7200, five descriptor
 * pairs, an all-zero terminator, FOURTEEN words - and asserts the
 * fetch count the printed structure implies (2 + 10 + 2), not a count
 * the model produced. Group 4 is the manual's own reuse structure
 * `$8080,$8D00` from node00C4, whose thirteen data lines are printed
 * arithmetic. Group 2 asserts the slot map against
 * am_chipset_slot_class - the frozen function, not this release's
 * formula - so the two can never silently disagree again.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED HERE, and the reason changed at
 * R0428 (a claim correction, ADR-0038 D8 - this suite is a WITNESS
 * SITE and its SCOPE is unchanged): serial output, colours 16-31, the
 * attach bit's meaning, sprite/playfield priority and node00BE's
 * DMA-off vertical bar are all CONSUMED SINCE R0428 (ADR-0038), and
 * spr_armed and HSTART with them - they are asserted by
 * tests/machine/test_denise_sprites.c, on the far side of the chip
 * boundary, because they are DENISE'S. Collision was F-SP11's last open
 * element and is CLAIMED at R0429 (ADR-0039), which closes the list.
 * This file asserts the write semantics that PRODUCE spr_armed and the
 * raw POS/CTL words, and claims nothing about what Denise does with
 * them - which is what it always did, and is now true for a better
 * reason than "it does not exist yet".
 *
 * THE TWO WRITE PATHS, and why both, exactly as R0410's and R0411's
 * suites use them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a channel can be armed at an exactly known
 *                  colour clock. Every timing assertion below needs
 *                  that precision.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives the
 *                  48-address DECODE with it, including the byte lanes
 *                  and the long-word pointer idiom.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2 and every one of the sixteen
 * sprite positions ($19-$37) exists on every line of every frame.
 *
 * NO ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are CPU-only
 * and never touch $DFF000 or Agnus. Disclosed per R0402 S-6's
 * precedent - the evidence below is purpose-built assertions against
 * the quoted AHRM nodes of the release's own research record
 * F-SP1..F-SP14.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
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
 * The addresses this release adds (ADR-0028 Decision 3) and the ones it
 * writes through. Spelled as literals and as arithmetic on F-SP2's own
 * printed strides: a test that imports its oracle from the
 * implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_DMACONR   0x00DFF002u
#define REG_DIWSTRT   0x00DFF08Eu
#define REG_DIWSTOP   0x00DFF090u
#define REG_DDFSTRT   0x00DFF092u
#define REG_DDFSTOP   0x00DFF094u
#define REG_DMACON    0x00DFF096u
#define REG_BPLCON0   0x00DFF100u
#define REG_BPL1MOD   0x00DFF108u
#define REG_BPL2MOD   0x00DFF10Au

/* F-SP2, address order: $120-$13E the eight PTH/PTL pairs, then per
 * sprite x at stride 8 from $140 - POS, CTL, DATA, DATB. */
#define REG_SPRPTH(n) (0x00DFF120u + (uint32_t)(n) * 4u)
#define REG_SPRPTL(n) (0x00DFF122u + (uint32_t)(n) * 4u)
#define REG_SPRPOS(n) (0x00DFF140u + (uint32_t)(n) * 8u)
#define REG_SPRCTL(n) (0x00DFF142u + (uint32_t)(n) * 8u)
#define REG_SPRDATA(n) (0x00DFF144u + (uint32_t)(n) * 8u)
#define REG_SPRDATB(n) (0x00DFF146u + (uint32_t)(n) * 8u)

/* The Copper's MOVE names a register OFFSET (IR1 bits 8-1, F-CP2), so a
 * list names $120 where the CPU names $DFF120. */
#define OFF_SPRPTH(n) (uint16_t)(0x0120u + (uint16_t)(n) * 4u)
#define OFF_SPRPTL(n) (uint16_t)(0x0122u + (uint16_t)(n) * 4u)
#define OFF_SPRCTL(n) (uint16_t)(0x0142u + (uint16_t)(n) * 8u)
#define OFF_BPL1MOD   0x0108u
#define OFF_BPL2MOD   0x010Au

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u   /* F-AG5 Table 7-6 bit 9, the master */
#define DMACON_BPLEN  0x0100u   /* F-AG5 Table 7-6 bit 8 */
#define DMACON_COPEN  0x0080u   /* F-AG5 Table 7-6 bit 7 */
#define DMACON_SPREN  0x0020u   /* F-AG5 Table 7-6 bit 5 - this release's */

#define BPLCON0_HIRES 0x8000u
#define BPU(n)        ((uint16_t)((uint16_t)(n) << 12))

/* The 18-bit word pointer's live field, bits 18:1 (F-SP7, BPLxPT's
 * shape). */
#define PT_MASK       0x0007FFFEu

/* THE SLOT MAP, THE TEST'S OWN TRANSCRIPTION of interpretation I-9:
 * sprite n owns slot A = $19 + 4n and slot B = $1B + 4n. Group 2
 * asserts these sixteen positions against am_chipset_slot_class - the
 * FROZEN R0395 function - so the formula and the grid cannot part
 * company silently. */
#define SLOT_A(n)     ((uint16_t)(0x0015u + 4u * (unsigned)(n)))   /* ADR-0030: Figure 6-9 as read */
#define SLOT_B(n)     ((uint16_t)(0x0017u + 4u * (unsigned)(n)))

/* [R0557 / ADR-0028 Amendment A1 (RATIFIED by Francesco 2026-11-10, "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b"): CC-21 re-decided - a
 * field's first control fetch is on line 25 on PAL (the end of node0169's pointer-update interval), no longer on line 1; the engine does nothing
 * on lines 0-24. Every check below that observed the first control pair at "line 1" observes it at CTRL_LINE; where a check drives to line 1
 * for another reason (the 0 -> 1 reset, which stays) it still says 1u. Was: the pair at line 1.] */
#define CTRL_LINE     25u

/* Chip-RAM layout: sprite structures, the Copper list, and a probe
 * word far from all of them. */
#define SPR_BASE(n)   (0x00003000u + (uint32_t)(n) * 0x40u)
#define STRUCT1       0x00002000u
#define STRUCT2       0x00002100u
#define NULL_SPRITE   0x00002200u
#define COPPER_LIST   0x00002800u

/* PAL: 227 CCK per line, 312 lines. */
#define FRAME_LINES   312u

/* ------------------------------------------------------------------ *
 * Bus-path and chipset-path helpers
 * ------------------------------------------------------------------ */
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

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/* One word into chip RAM through the UNTIMED storage path, so that
 * laying out a sprite structure costs no machine time. */
static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/* The pointer, composed the way F-SP7 says the halves compose: PTH
 * bits 18:16, PTL bits 15:1. Written through the chipset path so the
 * beam does not move. */
static void set_pointer(am_machine_t *m, unsigned n, uint32_t address)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTH + 2u * n),
               (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTL + 2u * n),
               (uint16_t)(address & 0xFFFEu));
}

/* SPREN under the master gate - F-SP6, and one switch for all eight
 * channels ("when you enable sprite DMA for one sprite, you enable DMA
 * for all the sprites", node00C2). */
static void enable_sprites(am_machine_t *m)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_SPREN));
}

/* The historical display window, PAL: DIWSTRT $2C81 / DIWSTOP $2CC1 is
 * the manual's own pair - lines 44..299 under F-BP7's complement rule.
 * The whole steal table presupposes this gate OPEN (the blind review's
 * N-1: theft exists only inside the vertical display window). */
static void open_display_window(am_machine_t *m)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
}

/*
 * Machine time is advanced ONLY through the bus (ADR-0013 Decision 1 /
 * 3(d)); nothing here writes timing.hpos or timing.vpos.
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

/*
 * WHICH OF THE SIXTEEN SPRITE POSITIONS THE BITPLANE ENGINE TAKES ON
 * ONE LINE - group 7's instrument, and it measures the CAUSE (the
 * engine's recorded claim, F-BP12's precedence) rather than the
 * consequence, so a row of the steal table is asserted even for a
 * channel that happens to be idle.
 *
 * `out[2n]` is sprite n's slot A and `out[2n+1]` its slot B.
 */
static int scan_stolen_slots(am_machine_t *m, uint16_t vpos, uint8_t *out)
{
    unsigned n;

    for (n = 0u; n < 16u; n++) {
        out[n] = 0u;
    }
    if (!drive_to(m, vpos, SLOT_A(0))) {
        return 0;
    }
    for (n = 0u; n < 16u; n++) {
        uint16_t want = ((n & 1u) == 0u) ? SLOT_A(n >> 1) : SLOT_B(n >> 1);

        if (m->timing.hpos != want) {
            return 0;
        }
        out[n] = (uint8_t)(am_chipset_bitplane_claims(&m->chipset) ? 1 : 0);
        if (n + 1u < 16u) {
            /* the sixteen positions are two colour clocks apart */
            if (am_bus_elapse(&m->bus, 2u, &m->memory) != AM_OK) {
                return 0;
            }
        }
    }
    return 1;
}

/* The expected set for one steal-table row, spelled as the LIST OF
 * COLOUR-CLOCK POSITIONS the design's table prints, and turned into
 * the sixteen-slot vector by the test's own I-9 arithmetic. */
static int stolen_matches(const uint8_t *seen, const uint16_t *cells, unsigned count)
{
    uint8_t want[16];
    unsigned i;

    for (i = 0u; i < 16u; i++) {
        want[i] = 0u;
    }
    for (i = 0u; i < count; i++) {
        unsigned n;
        int found = 0;

        for (n = 0u; n < 8u; n++) {
            if (cells[i] == SLOT_A(n)) {
                want[2u * n] = 1u;
                found = 1;
            } else if (cells[i] == SLOT_B(n)) {
                want[2u * n + 1u] = 1u;
                found = 1;
            }
        }
        if (!found) {
            return 0;   /* a cell outside the sprite region: the row is wrong */
        }
    }
    return memcmp(seen, want, sizeof(want)) == 0;
}

/* ------------------------------------------------------------------ *
 * State equality and wiring (ADR-0015 D8), copied field for field the
 * way every whole-machine suite in this project copies them. This is
 * the ELEVENTH such implementation, and the chipset memcmp covers all
 * FIFTY-SIX of R0412's new fields for nothing - which is exactly why
 * ADR-0028 D1 kept every one of them a scalar array.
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

/* Shared machines. am_machine_t carries a megabyte of storage, so the
 * suite keeps its instances in static storage rather than on the
 * stack. */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;

/* ================================================================== *
 * GROUP 1 - the registers: forty-eight selects in the ONE decode
 *           table, the composing pointer pairs, and THE ARM/DISARM
 *           WRITE SEMANTICS FROM ALL THREE WRITERS (the centrepiece)
 * ================================================================== */
static void test_group1_registers(void)
{
    unsigned n;
    unsigned k;
    int all_write;
    int all_selects;
    int all_zero;

    printf("test_group1_registers\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(machine_wiring_is_sound(&g_m), "and is wired the way am_machine_init wires it");

    /* ---- the reset state, and CC-19's pin ---- */
    all_zero = 1;
    for (n = 0u; n < 8u; n++) {
        if (g_m.chipset.spr_pt[n] != 0u || g_m.chipset.spr_pos[n] != 0u
                || g_m.chipset.spr_ctl[n] != 0u || den(&g_m)->spr_data[n] != 0u
                || den(&g_m)->spr_datb[n] != 0u || den(&g_m)->spr_armed[n] != 0u
                || g_m.chipset.spr_state[n] != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
            all_zero = 0;
        }
    }
    CHECK(all_zero,
          "*** all FIFTY-SIX sprite fields reset to zero, and the zero is CONVENTION "
          "CC-19 over a silence the research record SHOWS rather than assumes (F-SP14: "
          "node0171 is silent, and node00C2 says an uninitialized sprite \"could cause "
          "spurious sprite video\" - the hardware promises nothing)");
    CHECK((int)AM_CHIPSET_SPR_FETCH_CONTROL == 0,
          "*** FETCH_CONTROL is PINNED at 0 - the CC-17 pattern applied a second time, "
          "and load-bearing: am_chipset_init memsets the struct while am_chipset_reset "
          "writes every field, and the two agree only because the reset state IS the "
          "zero one");

    /* ---- the forty-eight decode rows ---- */
    all_write = 1;
    all_selects = 1;
    for (n = 0u; n < 8u; n++) {
        uint8_t sel = 0u;
        uint8_t cls = 0u;

        (void)am_chipset_custom_decode((uint16_t)(0x0120u + 4u * n), &sel, &cls);
        if (cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE) {
            all_write = 0;
        }
        if (sel != (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTH + 2u * n)) {
            all_selects = 0;
        }
        (void)am_chipset_custom_decode((uint16_t)(0x0122u + 4u * n), &sel, &cls);
        if (cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE) {
            all_write = 0;
        }
        if (sel != (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTH + 2u * n + 1u)) {
            all_selects = 0;
        }
        for (k = 0u; k < 4u; k++) {
            (void)am_chipset_custom_decode((uint16_t)(0x0140u + 8u * n + 2u * k),
                                           &sel, &cls);
            if (cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE) {
                all_write = 0;
            }
            if (sel != (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n + k)) {
                all_selects = 0;
            }
        }
    }
    CHECK(all_write && all_selects,
          "*** all FORTY-EIGHT sprite addresses decode to CLASS_WRITE and to the select "
          "F-SP2's own address order implies - $120-$13E the PTH/PTL pairs, then per "
          "channel at stride 8 from $140 POS, CTL, DATA, DATB. Explicit rows, not "
          "arithmetic: the table IS the spelling of the map (ADR-0028's C-14)");
    {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;
        int neighbours_clean;

        (void)am_chipset_custom_decode(0x011Cu, &sel, &cls);
        neighbours_clean = (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        (void)am_chipset_custom_decode(0x011Eu, &sel, &cls);
        neighbours_clean = neighbours_clean
                           && (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        /* R0427 (ADR-0037 D2): the third probe was $0180/COLOR00, which
         * this release CLAIMS - a hard FAIL if left. It moves to $01F6,
         * inside node0060's RESERVED block $1E6-$1FC, the permanent
         * witness R0416 established. A CLAIM CORRECTION: the assertion
         * still says "the forty-eight rows claim exactly what F-SP2
         * prints", which is what it always meant. */
        (void)am_chipset_custom_decode(0x01F6u, &sel, &cls);
        neighbours_clean = neighbours_clean
                           && (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE);
        CHECK(neighbours_clean,
              "...and the region's neighbours stay UNCLAIMED - $11C, $11E and the "
              "reserved $1F6 decode to CLASS_NONE, so the forty-eight rows claim "
              "exactly what F-SP2 prints and nothing is masked into an offset that "
              "exists");
    }

    /* ---- the composing pointer pairs (F-SP7, BPLxPT's exact shape) ---- */
    CHECK(bus_write16(&g_m, REG_SPRPTH(0), 0xFFFFu) == AM_OK
              && g_m.chipset.spr_pt[0] == 0x00070000u,
          "*** SPR0PTH contributes bits 18:16 ONLY - F-SP7's \"high 3 bits\", the same "
          "shape BPLxPT and COPxLC already have, so $FFFF leaves $00070000 and not one "
          "bit below it");
    CHECK(bus_write16(&g_m, REG_SPRPTL(0), 0xFFFFu) == AM_OK
              && g_m.chipset.spr_pt[0] == PT_MASK,
          "...and SPR0PTL contributes bits 15:1 with bit 0 FORCED 0 - word alignment is "
          "the pointer's own (F-SP7), so the composed value is exactly the 18-bit live "
          "field $0007FFFE");
    CHECK(bus_write16(&g_m, REG_SPRPTH(0), 0x0000u) == AM_OK
              && g_m.chipset.spr_pt[0] == 0x0000FFFEu,
          "NEITHER HALF DISTURBS THE OTHER'S BITS: clearing PTH leaves PTL's fifteen "
          "bits standing");
    CHECK(am_memory_write32(&g_m.memory, REG_SPRPTH(3), 0x00034568u) == AM_OK
              && g_m.chipset.spr_pt[3] == 0x00034568u,
          "*** and THE LONG-WORD IDIOM works through the existing two-word path with no "
          "new mechanism - a 32-bit write at $DFF12C is SPR3PTH then SPR3PTL, which is "
          "how F-SP10's own listing initializes a sprite pointer");

    /* ---- direction: all forty-eight are WRITE-ONLY (F-SP2) ---- */
    CHECK(bus_read16(&g_m, REG_SPRPTH(3)) == 0x0000u
              && bus_read16(&g_m, REG_SPRPOS(3)) == 0x0000u
              && bus_read16(&g_m, REG_SPRCTL(3)) == 0x0000u
              && bus_read16(&g_m, REG_SPRDATA(3)) == 0x0000u
              && bus_read16(&g_m, REG_SPRDATB(3)) == 0x0000u,
          "*** every sprite address is WRITE-ONLY in F-SP2's own direction column: a "
          "read is a direction mismatch and falls to the window's placeholder $0000, "
          "never to the register");

    /* ---- POS, CTL and DATB store; CTL stores RAW (SRC-3) ---- */
    CHECK(bus_write16(&g_m, REG_SPRPOS(2), 0x6D60u) == AM_OK
              && g_m.chipset.spr_pos[2] == 0x6D60u,
          "SPRxPOS stores the word whole - SV7-0 in bits 15-8, SH8-1 in bits 7-0 "
          "(F-SP3)");
    CHECK(bus_write16(&g_m, REG_SPRCTL(2), 0xFFFFu) == AM_OK
              && g_m.chipset.spr_ctl[2] == 0xFFFFu,
          "*** SPRxCTL stores the word RAW, every bit of it - which is what lets SRC-3 "
          "be RECORDED rather than decided: chapter 4 prints the reserved span as bits "
          "6-3 and Appendix A prints \"06-04\" with no bit-3 row, and the engine derives "
          "only VSTOP/SV8/EV8, so both readings behave identically");
    CHECK(bus_write16(&g_m, REG_SPRDATB(2), 0x1234u) == AM_OK
              && den(&g_m)->spr_datb[2] == 0x1234u,
          "SPRxDATB stores the word whole - node00CF's \"holding registers for the data "
          "obtained by DMA cycles\"");

    /* ---- WRITER ONE: the CPU, through the bus ---- */
    CHECK(bus_write16(&g_m, REG_SPRDATA(2), 0x4711u) == AM_OK
              && den(&g_m)->spr_data[2] == 0x4711u && den(&g_m)->spr_armed[2] == 1u,
          "*** WRITER ONE, the CPU: a SPRxDATA write ARMS the channel (node0040, F-SP4 "
          "- the A-buffer write is what re-enables the comparator)");
    CHECK(bus_write16(&g_m, REG_SPRCTL(2), 0x7200u) == AM_OK
              && den(&g_m)->spr_armed[2] == 0u,
          "*** ...and a SPRxCTL write DISARMS it - node003F verbatim: \"writing this "
          "address disables sprite horizontal comparator circuit\"");
    CHECK(bus_write16(&g_m, REG_SPRDATB(2), 0x9999u) == AM_OK
              && den(&g_m)->spr_armed[2] == 0u,
          "and a DATB write changes the armed flag NEITHER way - F-SP9's manual-mode "
          "order is DATB THEN DATA precisely because only the second of them arms");

    /* ---- WRITER TWO: a Copper MOVE, through the same dispatch ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, COPPER_LIST + 0u, (uint16_t)(0x0144u));      /* MOVE SPR0DATA */
    put(&g_m, COPPER_LIST + 2u, 0x5AA5u);
    put(&g_m, COPPER_LIST + 4u, (uint16_t)(OFF_SPRCTL(0)));/* MOVE SPR0CTL  */
    put(&g_m, COPPER_LIST + 6u, 0x7200u);
    put(&g_m, COPPER_LIST + 8u, 0xFFFFu);                  /* the stop WAIT */
    put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
    if (drive_to(&g_m, 5u, 0x0000u)) {
        /* Armed HERE, not at compose time: a list armed before the beam
         * is driven would have run to completion during the drive. */
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL,
                   (uint16_t)(COPPER_LIST & 0xFFFEu));
        (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
        (void)am_bus_elapse(&g_m.bus, 4u, &g_m.memory);
        CHECK(den(&g_m)->spr_data[0] == 0x5AA5u && den(&g_m)->spr_armed[0] == 1u,
              "*** WRITER TWO, the Copper: a MOVE to SPR0DATA reaches the SAME dispatch "
              "the CPU does (am_chipset_custom_write_offset -> am_chipset_custom_write) "
              "and carries the SAME side effect - the channel is armed");
        (void)am_bus_elapse(&g_m.bus, 4u, &g_m.memory);
        CHECK(g_m.chipset.spr_ctl[0] == 0x7200u && den(&g_m)->spr_armed[0] == 0u,
              "...and its MOVE to SPR0CTL disarms it again. ONE dispatch, and the "
              "Copper is not a second spelling of it (ADR-0028 D3 / Alternative D)");
    } else {
        CHECK(0, "the machine reached line 5");
    }

    /* ---- WRITER THREE: the channel's own DMA fetch ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);     /* control word 1 -> POS */
    put(&g_m, STRUCT1 + 2u, 0x7200u);     /* control word 2 -> CTL, disarms */
    set_pointer(&g_m, 0u, STRUCT1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0DATA, 0x1111u);   /* armed by the CPU */
    enable_sprites(&g_m);
    if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_A(0) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
        CHECK(g_m.chipset.spr_pos[0] == 0x6D60u && den(&g_m)->spr_armed[0] == 1u,
              "*** WRITER THREE, the channel itself: its slot-A word lands in SPR0POS "
              "through the same write path - node00C8, \"the pointers write these words "
              "into SPRxPOS and SPRxCTL\" - and a POS write arms nothing");
        (void)am_bus_elapse(&g_m.bus, 2u, &g_m.memory);
        CHECK(g_m.chipset.spr_ctl[0] == 0x7200u && den(&g_m)->spr_armed[0] == 0u,
              "*** ...and its slot-B word lands in SPR0CTL AND DISARMS THE CHANNEL. "
              "Three writers, one semantics: modelling arm/disarm for CPU writes alone "
              "would have been the two-spelling defect ADR-0028's Alternative D rejects");
    } else {
        CHECK(0, "the machine reached line 1");
    }

    /* ---- reset, after churn ---- */
    CHECK(am_machine_reset(&g_m) == AM_OK, "a machine resets");
    all_zero = 1;
    for (n = 0u; n < 8u; n++) {
        if (g_m.chipset.spr_pt[n] != 0u || g_m.chipset.spr_pos[n] != 0u
                || g_m.chipset.spr_ctl[n] != 0u || den(&g_m)->spr_data[n] != 0u
                || den(&g_m)->spr_datb[n] != 0u || den(&g_m)->spr_armed[n] != 0u
                || g_m.chipset.spr_state[n] != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
            all_zero = 0;
        }
    }
    CHECK(all_zero,
          "*** am_chipset_reset zeroes ALL FIFTY-SIX explicitly - it may not memset the "
          "struct, because `initialized` has to survive a RESET instruction, so one "
          "omitted line would be a non-deterministic machine (node0171: the RESET "
          "instruction \"works much like external reset or power on\")");
}

/* ================================================================== *
 * GROUP 2 - the control fetch end to end, and THE SIXTEEN SLOT
 *           POSITIONS asserted against R0395's FROZEN grid
 * ================================================================== */
static void test_group2_slots_and_control_fetch(void)
{
    unsigned n;

    printf("test_group2_slots_and_control_fetch\n");

    /*
     * The sixteen assertions the design asks for by name. They compare
     * THIS TEST'S transcription of interpretation I-9 ($19+4n, $1B+4n)
     * against am_chipset_slot_class - R0395's frozen function, which
     * knows only that the sixteen odd positions of $15-$33 are the
     * sprite region and nothing about which channel owns which. The
     * point of asserting them is F-1, the blocker that failed ADR-0028
     * revision 1 at Gate 2: its closed form put sprites 4-7 OUTSIDE the
     * frozen region, and the prose and the formula disagreed with each
     * other for a whole revision.
     */
    for (n = 0u; n < 8u; n++) {
        am_slot_class_t cls_a = AM_SLOT_CLASS_FREE;
        am_slot_class_t cls_b = AM_SLOT_CLASS_FREE;
        char msg[192];

        (void)am_chipset_slot_class(SLOT_A(n), &cls_a);
        snprintf(msg, sizeof(msg),
                 "sprite %u's slot A is $%02X, and R0395's frozen grid classes it "
                 "AM_SLOT_CLASS_SPRITE", n, (unsigned)SLOT_A(n));
        CHECK(cls_a == AM_SLOT_CLASS_SPRITE, msg);

        (void)am_chipset_slot_class(SLOT_B(n), &cls_b);
        snprintf(msg, sizeof(msg),
                 "sprite %u's slot B is $%02X, and the frozen grid classes it "
                 "AM_SLOT_CLASS_SPRITE too", n, (unsigned)SLOT_B(n));
        CHECK(cls_b == AM_SLOT_CLASS_SPRITE, msg);
    }
    {
        unsigned covered = 0u;
        uint16_t hpos;

        for (hpos = 0x0014u; hpos <= 0x0037u; hpos++) {   /* the whole $14-$37 span: $15-$33 sprite, $35/$37 free (ADR-0030) */
            am_slot_class_t cls = AM_SLOT_CLASS_FREE;

            (void)am_chipset_slot_class(hpos, &cls);
            if (cls == AM_SLOT_CLASS_SPRITE) {
                covered++;
                for (n = 0u; n < 8u; n++) {
                    if (hpos == SLOT_A(n) || hpos == SLOT_B(n)) {
                        break;
                    }
                }
                if (n == 8u) {
                    covered = 999u;   /* a sprite slot no channel owns */
                }
            }
        }
        CHECK(covered == 16u,
              "*** and the map is EXHAUSTIVE AND EXACT: the eight pairs cover all "
              "sixteen AM_SLOT_CLASS_SPRITE positions of $15-$33 and claim not one "
              "position outside them - F-SP1's \"16 cycles for sprite DMA (2 words per "
              "channel)\", node012B's own figure");
    }

    /*
     * END TO END: eight channels, eight distinct structures, and the
     * colour clock each word actually lands on.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (n = 0u; n < 8u; n++) {
        put(&g_m, SPR_BASE(n) + 0u, (uint16_t)(0x1000u + n));   /* -> POS */
        put(&g_m, SPR_BASE(n) + 2u, (uint16_t)(0x2000u + n));   /* -> CTL */
        set_pointer(&g_m, n, SPR_BASE(n));
    }
    enable_sprites(&g_m);
    if (drive_to(&g_m, CTRL_LINE, 0x0010u)) {   /* [R0557 / ADR-0028 A1: was line 1] */
        uint16_t at_pos[8];
        uint16_t at_ctl[8];
        int ok_a = 1;
        int ok_b = 1;
        unsigned step;

        for (n = 0u; n < 8u; n++) {
            at_pos[n] = 0xFFFFu;
            at_ctl[n] = 0xFFFFu;
        }
        for (step = 0u; step < 0x40u; step++) {
            for (n = 0u; n < 8u; n++) {
                if (at_pos[n] == 0xFFFFu
                        && g_m.chipset.spr_pos[n] == (uint16_t)(0x1000u + n)) {
                    at_pos[n] = g_m.timing.hpos;
                }
                if (at_ctl[n] == 0xFFFFu
                        && g_m.chipset.spr_ctl[n] == (uint16_t)(0x2000u + n)) {
                    at_ctl[n] = g_m.timing.hpos;
                }
            }
            if (am_bus_elapse(&g_m.bus, 1u, &g_m.memory) != AM_OK) {
                break;
            }
        }
        for (n = 0u; n < 8u; n++) {
            char msg[192];

            snprintf(msg, sizeof(msg),
                     "sprite %u's control pair lands at $%02X (POS) and $%02X (CTL) - "
                     "its own two slots, and nowhere else on the line",
                     n, (unsigned)at_pos[n], (unsigned)at_ctl[n]);
            CHECK(at_pos[n] == SLOT_A(n) && at_ctl[n] == SLOT_B(n), msg);
            if (at_pos[n] != SLOT_A(n)) {
                ok_a = 0;
            }
            if (at_ctl[n] != SLOT_B(n)) {
                ok_b = 0;
            }
        }
        CHECK(ok_a && ok_b,
              "*** SLOT A CARRIES THE LINE'S FIRST WORD AND SLOT B THE SECOND, for all "
              "eight channels at once - node00C8's \"the pointers write these words "
              "into SPRxPOS and SPRxCTL\", in the pointer's own order");

        {
            int pointers_ok = 1;
            int states_ok = 1;

            for (n = 0u; n < 8u; n++) {
                if (g_m.chipset.spr_pt[n] != SPR_BASE(n) + 4u) {
                    pointers_ok = 0;
                }
                if (g_m.chipset.spr_state[n]
                        != (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART) {
                    states_ok = 0;
                }
            }
            CHECK(pointers_ok,
                  "*** every pointer advanced by exactly FOUR bytes - two per SUCCESSFUL "
                  "fetch, masked to the 18-bit live field after each (F-SP7); a channel "
                  "costs at most two colour clocks per line and takes no more");
            CHECK(states_ok,
                  "...and every channel is in WAIT_VSTART, because slot B's POSITION "
                  "passed - the transition binds to the position, not to the fetch "
                  "(CC-20 rev 2)");
        }
    } else {
        CHECK(0, "the machine reached line 1");
    }

    /* The bench posture: no storage view, nothing fetched, and the
     * sequencing still proceeds. R0410's own shape - the machine's bus
     * elapsed against a NULL view - so no test writes a beam counter. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (n = 0u; n < 8u; n++) {
        put(&g_m, SPR_BASE(n) + 0u, (uint16_t)(0x1000u + n));
        put(&g_m, SPR_BASE(n) + 2u, (uint16_t)(0x2000u + n));
        set_pointer(&g_m, n, SPR_BASE(n));
    }
    enable_sprites(&g_m);
    if (drive_to(&g_m, CTRL_LINE, 0x0000u)) {   /* [R0557 / ADR-0028 A1: was line 1] */
        (void)am_bus_elapse(&g_m.bus, 227u, NULL);
        CHECK(g_m.chipset.spr_pt[0] == SPR_BASE(0) && g_m.chipset.spr_pos[0] == 0u,
              "*** a NULL storage view fetches NOTHING and advances no pointer - the "
              "bench posture R0410 established, inherited unchanged and now with a "
              "third reader");
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
              "...but the POSITIONAL SEQUENCING still proceeds: slot B's position "
              "passed, so the channel left FETCH_CONTROL with nothing fetched. That is "
              "CC-20 rev 2's denial semantics, and it is what stops a starved channel "
              "walking memory forever (ADR-0028 Alternative B, rejected)");
    } else {
        CHECK(0, "the machine reached line 1");
    }
}

/* ================================================================== *
 * GROUP 3 - THE MANUAL'S OWN SPACESHIP (F-SP10, node00BD/00C6):
 *           fourteen printed words, and the model reads exactly
 *           fourteen - 2 control + 10 data + 2 terminator
 * ================================================================== */
static void test_group3_the_spaceship(void)
{
    unsigned i;

    printf("test_group3_the_spaceship\n");

    /*
     * THE STRUCTURE IS THE MANUAL'S, TRANSCRIBED. node00BD's spaceship
     * sits at V=65, H=128 and its control words are printed as
     * $6D60,$7200:
     *
     *   $6D60  POS  SV7-0 = $6D = 109 = 65 + 44, the NTSC vertical
     *               window offset (node00B3); SH8-1 = $60, i.e.
     *               HSTART = 192 = 128 + 64 (node00B2)
     *   $7200  CTL  EV7-0 = $72 = 114 = 109 + 5, so the sprite is five
     *               lines tall - VSTOP is "the line AFTER the last
     *               displayed row" (F-SP5); ATT, SV8, EV8 and SH0 all 0
     *
     * Then five descriptor pairs (the structure's own five lines), then
     * the recommended all-zero terminating longword. FOURTEEN WORDS,
     * and the count is the printed structure's, not the model's.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);
    put(&g_m, STRUCT1 + 2u, 0x7200u);
    for (i = 0u; i < 5u; i++) {
        put(&g_m, STRUCT1 + 4u + 4u * i, (uint16_t)(0xA100u + 0x0100u * i));
        put(&g_m, STRUCT1 + 6u + 4u * i, (uint16_t)(0xB100u + 0x0100u * i));
    }
    put(&g_m, STRUCT1 + 24u, 0x0000u);
    put(&g_m, STRUCT1 + 26u, 0x0000u);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);

    CHECK(((0x7200u >> 8) & 0xFFu) - ((0x6D60u >> 8) & 0xFFu) == 5u,
          "the printed pair's own arithmetic: VSTOP $72 minus VSTART $6D is 5, which is "
          "the five descriptor pairs the structure contains (F-SP5, height = VSTOP - "
          "VSTART)");

    /* ---- the control pair, at line 1 (CC-21) ---- */
    if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_B(0) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
        CHECK(g_m.chipset.spr_pos[0] == 0x6D60u && g_m.chipset.spr_ctl[0] == 0x7200u,
              "*** the control pair loads at LINE 1 - convention CC-21's own clause (2) "
              "is what puts it there: line 0 is unconditionally the software's, whatever "
              "state a channel is in");
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 4u
                  && g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
              "...two words read, pointer at +4, and the channel waiting for VSTART");
        CHECK(den(&g_m)->spr_armed[0] == 0u,
              "and DISARMED, by its own CTL write - the channel disarms itself through "
              "exactly the path a CPU write uses (node003F)");
    } else {
        CHECK(0, "the machine reached line 1");
    }

    /* ---- 107 quiet lines: a WAIT costs no memory cycle ---- */
    if (drive_to(&g_m, 108u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 4u,
              "*** lines 2-108 fetch NOTHING: WAIT_VSTART compares and does not read, so "
              "the pointer has not moved in 107 lines - \"the slot stays open\" "
              "(node012B), which is what leaves it to the blitter one day");
    } else {
        CHECK(0, "the machine reached line 108");
    }

    /* ---- line 109: the WAIT matches, and ACTIVE acts on THIS line ---- */
    if (drive_to(&g_m, 109u, (uint16_t)(SLOT_A(0) + 1u))) {
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_ACTIVE
                  && den(&g_m)->spr_data[0] == 0xA100u,
              "*** at LINE 109 = VSTART the comparison is satisfied at slot A, and "
              "ACTIVE's own slot-A action runs ON THE SAME LINE - rev 1's \"next line\" "
              "was blocker F-2(a) and is retracted");
        CHECK(den(&g_m)->spr_armed[0] == 1u,
              "...and the DATA write ARMS the channel again (node0040) - the first "
              "fetched data word is what re-enables it");
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 6u,
              "one word read at slot A: the pointer is at +6");
        (void)am_bus_elapse(&g_m.bus, 2u, &g_m.memory);
        CHECK(den(&g_m)->spr_datb[0] == 0xB100u
                  && g_m.chipset.spr_pt[0] == STRUCT1 + 8u,
              "*** and slot B takes the SECOND word into DATB - LOW-THEN-HIGH, the "
              "pointer's own order: node00C8's first word to SPRxDATA, second to "
              "SPRxDATB");
    } else {
        CHECK(0, "the machine reached line 109");
    }

    /* ---- lines 110-113: the remaining four pairs ---- */
    if (drive_to(&g_m, 113u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(den(&g_m)->spr_data[0] == 0xA500u && den(&g_m)->spr_datb[0] == 0xB500u,
              "lines 110-113 carry the remaining four pairs, in order - the fifth is "
              "$A500/$B500");
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 24u,
              "*** ten data words read across five lines, two per line and not one more "
              "- F-SP8's own reason for the blank-line rule: \"only two DMA cycles per "
              "horizontal scan line are allotted to each of the eight channels\"");
    } else {
        CHECK(0, "the machine reached line 113");
    }

    /* ---- line 114 = VSTOP: the terminator lands in POS/CTL ---- */
    if (drive_to(&g_m, 114u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pos[0] == 0x0000u && g_m.chipset.spr_ctl[0] == 0x0000u,
              "*** at LINE 114 = VSTOP the next two words go to POS and CTL INSTEAD of "
              "the data registers (node00BD/00C8) - reuse and termination are ONE "
              "mechanism, and this structure's is the recommended all-zero longword");
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART
                  && den(&g_m)->spr_armed[0] == 0u,
              "...the channel is back in WAIT_VSTART and disarmed by that CTL write");
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 28u,
              "*** FOURTEEN WORDS IN TOTAL - 2 control + 10 data + 2 terminator = 28 "
              "bytes of pointer travel, which is exactly the printed structure's own "
              "length. The count comes from the manual, not from the model");
    } else {
        CHECK(0, "the machine reached line 114");
    }

    /* ---- the rest of the field: VSTART 0 is below the beam ---- */
    if (drive_to(&g_m, 311u, 0x00E2u)) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 28u,
              "*** and the channel is DONE for the field: VSTART 0 is below every later "
              "evaluation point, so \"this sprite will not be reused in this display "
              "field\" (node00BD) - the terminator needs no special case in the model, "
              "which is why the recommended idiom is an all-zero longword");
        CHECK(den(&g_m)->spr_data[0] == 0xA500u && den(&g_m)->spr_datb[0] == 0xB500u,
              "...and the last-fetched line is still in the holding registers, "
              "untouched - the state node00BE's DMA-off vertical bar is rendered from "
              "since R0428 (ADR-0038 D3, in den_sprites; asserted by "
              "test_denise_sprites.c group 6)");
    } else {
        CHECK(0, "the machine reached the end of the frame");
    }
}

/* ================================================================== *
 * GROUP 4 - REUSE WITHIN ONE FIELD (node00C4's own second structure),
 *           the blank-line rule, and the ZERO-HEIGHT edge
 * ================================================================== */
static void test_group4_reuse_and_zero_height(void)
{
    unsigned i;

    printf("test_group4_reuse_and_zero_height\n");

    /*
     * node00C4's reuse example, transcribed: the spaceship again, then
     * a SECOND usage whose control words are printed as $8080,$8D00 -
     * VSTART $80 = 128, VSTOP $8D = 141, thirteen display lines
     * (128-140). The two usages are separated by thirteen blank lines,
     * which more than satisfies the manual's own requirement of at
     * least one "because the sprite channel needs the time during the
     * blank line to fetch the control word describing the next usage".
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT2 + 0u, 0x6D60u);
    put(&g_m, STRUCT2 + 2u, 0x7200u);
    for (i = 0u; i < 5u; i++) {
        put(&g_m, STRUCT2 + 4u + 4u * i, (uint16_t)(0xC100u + 0x0100u * i));
        put(&g_m, STRUCT2 + 6u + 4u * i, (uint16_t)(0xD100u + 0x0100u * i));
    }
    put(&g_m, STRUCT2 + 24u, 0x8080u);
    put(&g_m, STRUCT2 + 26u, 0x8D00u);
    for (i = 0u; i < 13u; i++) {
        put(&g_m, STRUCT2 + 28u + 4u * i, (uint16_t)(0xE100u + 0x0100u * i));
        put(&g_m, STRUCT2 + 30u + 4u * i, (uint16_t)(0xF100u + 0x0100u * i));
    }
    put(&g_m, STRUCT2 + 80u, 0x0000u);
    put(&g_m, STRUCT2 + 82u, 0x0000u);
    set_pointer(&g_m, 0u, STRUCT2);
    enable_sprites(&g_m);

    CHECK(((0x8D00u >> 8) & 0xFFu) - ((0x8080u >> 8) & 0xFFu) == 13u,
          "the printed second structure's own arithmetic: VSTOP $8D minus VSTART $80 is "
          "13 display lines, 128 through 140");

    if (drive_to(&g_m, 114u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pos[0] == 0x8080u && g_m.chipset.spr_ctl[0] == 0x8D00u,
              "*** the FIRST usage's VSTOP line loads the SECOND usage's control pair - "
              "reuse and termination are the same mechanism (F-SP4), and which one it "
              "is depends only on what the next two words happen to say");
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART
                  && g_m.chipset.spr_pt[0] == STRUCT2 + 28u,
              "...and the channel is waiting again, 28 bytes into the structure");
    } else {
        CHECK(0, "the machine reached line 114");
    }

    if (drive_to(&g_m, 127u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT2 + 28u,
              "*** the thirteen BLANK LINES 115-127 fetch nothing at all - which is why "
              "node00C4 requires at least one of them between two usages, and it is the "
              "strongest fidelity argument on the record for evaluating VSTART at slot "
              "A rather than after the pair");
    } else {
        CHECK(0, "the machine reached line 127");
    }

    if (drive_to(&g_m, 128u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_ACTIVE
                  && den(&g_m)->spr_data[0] == 0xE100u
                  && den(&g_m)->spr_datb[0] == 0xF100u,
              "the second usage starts on LINE 128 = its own VSTART, with its first "
              "descriptor pair");
    } else {
        CHECK(0, "the machine reached line 128");
    }

    if (drive_to(&g_m, 140u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(den(&g_m)->spr_data[0] == 0xED00u && den(&g_m)->spr_datb[0] == 0xFD00u
                  && g_m.chipset.spr_pt[0] == STRUCT2 + 80u,
              "*** thirteen pairs across lines 128-140, twenty-six words, and the "
              "pointer exactly where the printed structure says the terminator begins");
    } else {
        CHECK(0, "the machine reached line 140");
    }

    if (drive_to(&g_m, 311u, 0x00E2u)) {
        CHECK(g_m.chipset.spr_pos[0] == 0x0000u && g_m.chipset.spr_ctl[0] == 0x0000u
                  && g_m.chipset.spr_pt[0] == STRUCT2 + 84u,
              "*** BOTH USAGES IN ONE FRAME - forty-two words in all (2 + 10 + 2 + 26 + "
              "2), and the field ends with the terminator loaded. One channel, two "
              "sprites on the screen, which is what F-SP8's reuse buys");
    } else {
        CHECK(0, "the machine reached the end of the frame");
    }

    /*
     * THE DISCLOSED EDGE (ADR-0028's CC-21 row): a VSTART equal to the
     * line its own control pair was fetched on cannot match, because
     * that line's evaluation point - slot A - has already passed. The
     * edge is disclosed rather than smoothed away, and its one visible
     * cost is a configuration node00C4 forbids outright.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D00u);       /* usage 1: VSTART 109 ... */
    put(&g_m, STRUCT1 + 2u, 0x7200u);       /* ... VSTOP 114 */
    for (i = 0u; i < 5u; i++) {
        put(&g_m, STRUCT1 + 4u + 4u * i, 0x1111u);
        put(&g_m, STRUCT1 + 6u + 4u * i, 0x2222u);
    }
    put(&g_m, STRUCT1 + 24u, 0x7200u);      /* usage 2: VSTART 114 - THE EDGE */
    put(&g_m, STRUCT1 + 26u, 0x7800u);      /* VSTOP 120 */
    put(&g_m, STRUCT1 + 28u, 0x3333u);
    put(&g_m, STRUCT1 + 30u, 0x4444u);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);
    if (drive_to(&g_m, 311u, 0x00E2u)) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 28u
                  && den(&g_m)->spr_data[0] == 0x1111u,
              "*** THE DISCLOSED EDGE, asserted: a second usage whose VSTART equals the "
              "line its own control pair was fetched on never matches - the evaluation "
              "point has passed - so the channel goes quiet for the field instead of "
              "displaying. Disclosed in ADR-0028's CC-21 row, and unreachable in a "
              "listing that obeys node00C4's blank-line requirement");
    } else {
        CHECK(0, "the machine reached the end of the frame");
    }

    /*
     * THE ZERO-HEIGHT EDGE (F-SP4: "VSTOP - VSTART = 0 -> no output;
     * the next pair becomes control"). Rev 1 said the VSTOP transition
     * happened on the line AFTER the match, which made this case
     * incoherent; blocker F-2(a) retracted it. Here a chain of
     * zero-height pairs walks one control pair per line.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D00u);   put(&g_m, STRUCT1 + 2u, 0x6D00u);
    put(&g_m, STRUCT1 + 4u, 0x6E00u);   put(&g_m, STRUCT1 + 6u, 0x6E00u);
    put(&g_m, STRUCT1 + 8u, 0x6F00u);   put(&g_m, STRUCT1 + 10u, 0x6F00u);
    put(&g_m, STRUCT1 + 12u, 0x7000u);  put(&g_m, STRUCT1 + 14u, 0x7000u);
    put(&g_m, STRUCT1 + 16u, 0x0000u);  put(&g_m, STRUCT1 + 18u, 0x0000u);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);
    if (drive_to(&g_m, 109u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pos[0] == 0x6E00u && g_m.chipset.spr_ctl[0] == 0x6E00u,
              "*** ZERO HEIGHT (VSTOP == VSTART): the VSTOP test is evaluated FIRST and "
              "on the VERY line the WAIT matched, so line 109's pair is a CONTROL pair "
              "and no data is fetched at all");
    } else {
        CHECK(0, "the machine reached line 109");
    }
    if (drive_to(&g_m, 112u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_pos[0] == 0x0000u && g_m.chipset.spr_ctl[0] == 0x0000u
                  && g_m.chipset.spr_pt[0] == STRUCT1 + 20u,
              "...and a chain of them fetches ONE control pair per line, lines 109 "
              "through 112, until the terminator - ten words, no data word among them");
    } else {
        CHECK(0, "the machine reached line 112");
    }
    CHECK(den(&g_m)->spr_data[0] == 0x0000u && den(&g_m)->spr_datb[0] == 0x0000u
              && den(&g_m)->spr_armed[0] == 0u,
          "*** and the data registers were NEVER written, so the channel never armed: a "
          "zero-height sprite produces no output, which is exactly what F-SP4 says it "
          "does");
}

/* ================================================================== *
 * GROUP 5 - THE GATE: SPREN under DMAEN, evaluated at each slot, and
 *           a SHUT GATE FREEZES THE CHANNEL - distinct from denial
 * ================================================================== */
static void test_group5_the_gate(void)
{
    printf("test_group5_the_gate\n");

    /* ---- SPREN off: the reset silence, with an observable ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);
    put(&g_m, STRUCT1 + 2u, 0x7200u);
    set_pointer(&g_m, 0u, STRUCT1);
    if (drive_to(&g_m, 2u, 0x0000u)) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 && g_m.chipset.spr_pos[0] == 0u
                  && g_m.chipset.spr_state[0]
                     == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
              "*** with SPREN clear NOTHING happens - no fetch, no pointer advance, and "
              "no state change either. The reset silence finally has an observable: "
              "DMACON's bit 5 is load-bearing from this release on (F-SP6)");
    } else {
        CHECK(0, "the machine reached line 2");
    }

    /* ---- SPREN alone is not enough: DMAEN is the master ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);
    put(&g_m, STRUCT1 + 2u, 0x7200u);
    set_pointer(&g_m, 0u, STRUCT1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_SPREN));
    if (drive_to(&g_m, 2u, 0x0000u)) {
        CHECK(g_m.chipset.spr_pt[0] == STRUCT1 && g_m.chipset.spr_pos[0] == 0u,
              "*** SPREN alone fetches nothing: the gate is the AND of two bits, "
              "DMAEN's documented master role over \"the channels at bits 8-0\" "
              "(F-AG5's Table 7-6) applied for the fourth time");
    } else {
        CHECK(0, "the machine reached line 2");
    }

    /* ---- A SHUT GATE FREEZES THE CHANNEL ENTIRELY (C-17) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);
    put(&g_m, STRUCT1 + 2u, 0x7200u);
    put(&g_m, STRUCT1 + 4u, 0xAAAAu);
    put(&g_m, STRUCT1 + 6u, 0xBBBBu);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);
    if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_A(0) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
        CHECK(g_m.chipset.spr_pos[0] == 0x6D60u && g_m.chipset.spr_pt[0] == STRUCT1 + 2u,
              "slot A has fetched the first control word");
        /* CLR SPREN, between the pair's two slots. */
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);
        (void)am_bus_elapse(&g_m.bus, 4u, &g_m.memory);
        CHECK(g_m.chipset.spr_ctl[0] == 0x0000u && g_m.chipset.spr_pt[0] == STRUCT1 + 2u,
              "*** clearing SPREN between the pair's two slots stops the NEXT fetch and "
              "takes nothing back - the gate is evaluated AT EACH SLOT, exactly as the "
              "fetch engine's and the Copper's are");
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
              "*** ...AND THE SEQUENCING STOPS TOO: the channel is still in "
              "FETCH_CONTROL, where a DENIED slot B would have left it in WAIT_VSTART. "
              "A shut gate FREEZES the channel; denial only starves it. node00BE is the "
              "source: DMA off mid-display \"will continue to display the line of "
              "sprite data that was most recently fetched\" - nothing is cleared and "
              "nothing advances");
        /* SET SPREN again, after this line's sprite slots have passed. */
        /* [R0557 / ADR-0028 A1: the pair is on CTRL_LINE and the resume on the line after it. Was: lines 1 and 2.] */
        if (drive_to(&g_m, CTRL_LINE, 0x0040u)) {
            enable_sprites(&g_m);
            if (drive_to(&g_m, CTRL_LINE + 1u, (uint16_t)(SLOT_A(0) + 1u))) {
                CHECK(g_m.chipset.spr_pos[0] == 0x7200u
                          && g_m.chipset.spr_pt[0] == STRUCT1 + 4u,
                      "*** and it RESUMES WHERE IT STOOD: still FETCH_CONTROL, so the "
                      "next line's slot A is a POS write again - and it takes the word "
                      "the frozen slot B never read. Deterministic, and the direct "
                      "consequence of freezing rather than sequencing");
            } else {
                CHECK(0, "the machine reached the line after the control line");
            }
        } else {
            CHECK(0, "the machine reached hpos $40");
        }
    } else {
        CHECK(0, "the machine reached line 1");
    }

    /* ---- enable mid-frame: it picks up at the CURRENT state ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x6D60u);
    put(&g_m, STRUCT1 + 2u, 0x7200u);
    put(&g_m, STRUCT1 + 4u, 0x9001u);
    put(&g_m, STRUCT1 + 6u, 0x9002u);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);
    if (drive_to(&g_m, 2u, 0x0000u)) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);   /* CLR */
        if (drive_to(&g_m, 60u, 0x0000u)) {
            enable_sprites(&g_m);                                    /* SET again */
            if (drive_to(&g_m, 109u, (uint16_t)(SLOT_B(0) + 1u))) {
                CHECK(den(&g_m)->spr_data[0] == 0x9001u
                          && den(&g_m)->spr_datb[0] == 0x9002u,
                      "*** DMA re-enabled mid-frame picks up AT THE STATE MACHINE'S "
                      "CURRENT STATE: the channel had already loaded its control pair, "
                      "waited through the disabled span, and matched VSTART 109 on "
                      "schedule");
            } else {
                CHECK(0, "the machine reached line 109");
            }
        } else {
            CHECK(0, "the machine reached line 60");
        }
    } else {
        CHECK(0, "the machine reached line 2");
    }

    /* ---- manual mode: the write path alone, with SPREN off ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    set_pointer(&g_m, 5u, STRUCT1);
    CHECK(bus_read16(&g_m, REG_DMACONR) == 0x0000u,
          "no DMA of any kind is enabled");
    CHECK(bus_write16(&g_m, REG_SPRDATB(5), 0x00FFu) == AM_OK
              && den(&g_m)->spr_datb[5] == 0x00FFu && den(&g_m)->spr_armed[5] == 0u,
          "MANUAL MODE, F-SP9's own order - DATB first, and it arms nothing");
    CHECK(bus_write16(&g_m, REG_SPRDATA(5), 0xFF00u) == AM_OK
              && den(&g_m)->spr_data[5] == 0xFF00u && den(&g_m)->spr_armed[5] == 1u,
          "*** ...then DATA, which ARMS - and the whole sequence works with SPREN OFF, "
          "which is the source's own statement that the arm/disarm semantics belong to "
          "the WRITE PATH and not to the DMA engine (node00C7/0040)");
    CHECK(bus_write16(&g_m, REG_SPRPOS(5), 0x6D60u) == AM_OK
              && den(&g_m)->spr_armed[5] == 1u,
          "and a POS write - \"moves the sprite horizontally at any time\" (F-SP9) - "
          "leaves it armed");
    CHECK(bus_write16(&g_m, REG_SPRCTL(5), 0x7200u) == AM_OK
              && den(&g_m)->spr_armed[5] == 0u,
          "while a CTL write disarms it, DMA or no DMA");
    if (drive_to(&g_m, 3u, 0x0000u)) {
        CHECK(g_m.chipset.spr_pt[5] == STRUCT1,
              "*** and no DMA happened at any point: the pointer never moved, so manual "
              "mode really is the write path and nothing else");
    } else {
        CHECK(0, "the machine reached line 3");
    }
}

/* ================================================================== *
 * GROUP 6 - CONVENTION CC-21: the field restart in TWO clauses, and
 *           the node02D2 CROSS-ENGINE demonstration behind it
 * ================================================================== */
static void test_group6_the_field_restart(void)
{
    unsigned i;
    unsigned n;

    printf("test_group6_the_field_restart\n");

    /*
     * A CHANNEL STILL ACTIVE AT THE WRAP. This is the case that made
     * CC-21 two clauses rather than one equivalence (the Gate 2
     * re-attempt's C-16): it is reachable by any VSTOP >= 312, and
     * clause (1) and clause (2) say different things about it.
     *
     * VSTART 300, VSTOP 400 - both nine-bit, both above the PAL frame's
     * own 312 lines: SV8 and EV8 are CTL bits 2 and 1 (F-SP3), so the
     * control pair is $2C00,$9006.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, STRUCT1 + 0u, 0x2C00u);
    put(&g_m, STRUCT1 + 2u, 0x9006u);
    for (i = 4u; i < 52u; i += 2u) {
        put(&g_m, STRUCT1 + i, (uint16_t)(0x5000u + i));
    }
    put(&g_m, STRUCT1 + 52u, 0xDEADu);
    put(&g_m, STRUCT1 + 54u, 0xBEEFu);
    set_pointer(&g_m, 0u, STRUCT1);
    enable_sprites(&g_m);
    if (drive_to(&g_m, 311u, (uint16_t)(SLOT_B(0) + 1u))) {
        CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_ACTIVE
                  && g_m.chipset.spr_pt[0] == STRUCT1 + 52u,
              "*** a channel with VSTOP 400 is STILL ACTIVE at the last line of the "
              "field - twelve data lines, 300 through 311, twenty-four words - which is "
              "the case that makes CC-21 two clauses instead of one");
        if (drive_to(&g_m, 0u, 0x0040u)) {
            CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 52u,
                  "*** CC-21 CLAUSE (2): NO ENGINE FETCH ON LINE 0, whatever the state "
                  "- an ACTIVE channel does not fetch data there. Line 0 is "
                  "unconditionally the software's, and the demonstration below relies "
                  "on exactly this");
            /* [R0557 / ADR-0028 A1, D-A1.4: the channel ACTIVE at the wrap is reset at 0 -> 1 as before, fetches no data and
             * no pair on lines 1-24, and reads its pair on CTRL_LINE. Was: the pair on line 1.] */
            if (drive_to(&g_m, CTRL_LINE - 1u, (uint16_t)(SLOT_B(0) + 1u))) {
                CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 52u
                          && g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
                      "*** [R0557 / ADR-0028 A1] ...and on the last line before the control line it has "
                      "fetched NOTHING - no data word, no pair - and stands in FETCH_CONTROL: clause (1)'s "
                      "reset happened at 0 -> 1, clause (2) now keeps the engine idle through line 24");
            } else {
                CHECK(0, "the machine reached the last line before the control line");
            }
            if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_B(0) + 1u))) {
                CHECK(g_m.chipset.spr_pos[0] == 0xDEADu
                          && g_m.chipset.spr_ctl[0] == 0xBEEFu
                          && g_m.chipset.spr_pt[0] == STRUCT1 + 56u,
                      "*** CC-21 CLAUSE (1): every channel returns to FETCH_CONTROL at "
                      "the vpos 0 -> 1 boundary, so the control line's pair is a CONTROL pair "
                      "even for a channel that was mid-sprite at the wrap [R0557: was line 1's]");
                CHECK(g_m.chipset.spr_state[0] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
                      "...and it is waiting again");
            } else {
                CHECK(0, "the machine reached the control line of the next field");
            }
        } else {
            CHECK(0, "the machine reached line 0 of the next field");
        }
    } else {
        CHECK(0, "the machine reached line 311");
    }
    CHECK(g_m.chipset.spr_pt[0] == STRUCT1 + 56u,
          "*** AND THE POINTER WAS NOT RELOADED BY HARDWARE - it re-read from where it "
          "stood, faithfully. F-SP7 is explicit that pointers \"must be initialized by "
          "the processor or Copper every vertical blank time\"; a hardware reload would "
          "be fabricated convenience (ADR-0028 Alternative C, rejected)");

    /*
     * THE CROSS-ENGINE DEMONSTRATION - the manual's own
     * sprite_display.asm (node02D2), reconstructed. Its Copper list has
     * NO WAIT before the pointer MOVEs (it ends with the end-of-list
     * WAIT), so all sixteen pointer halves are rewritten on LINE 0.
     *
     * Two leading MOVEs, then the sixteen pointer halves: MOVE k's IR2
     * lands at hpos 4k-2 (the Copper takes two even slots per
     * instruction, F-CP1), so the EIGHTEENTH MOVE completes at hpos
     * 4*18-2 = $46 exactly. Every sprite slot on that line - $19
     * through $37 - has already passed by then, which is why CC-21
     * clause (2) is load-bearing rather than tidy.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (n = 0u; n < 8u; n++) {
        /* the STALE structures the pointers start on */
        put(&g_m, STRUCT2 + (uint32_t)n * 8u + 0u, (uint16_t)(0x5100u + n));
        put(&g_m, STRUCT2 + (uint32_t)n * 8u + 2u, (uint16_t)(0x5200u + n));
        /* the FRESH ones the Copper switches to */
        put(&g_m, SPR_BASE(n) + 0u, (uint16_t)(0x7100u + n));
        put(&g_m, SPR_BASE(n) + 2u, (uint16_t)(0x7200u + n));
        set_pointer(&g_m, n, STRUCT2 + (uint32_t)n * 8u);
    }
    put(&g_m, COPPER_LIST + 0u, OFF_BPL1MOD);   put(&g_m, COPPER_LIST + 2u, 0x0000u);
    put(&g_m, COPPER_LIST + 4u, OFF_BPL2MOD);   put(&g_m, COPPER_LIST + 6u, 0x0000u);
    for (n = 0u; n < 8u; n++) {
        uint32_t at = COPPER_LIST + 8u + (uint32_t)n * 8u;

        put(&g_m, at + 0u, OFF_SPRPTH(n));
        put(&g_m, at + 2u, (uint16_t)((SPR_BASE(n) >> 16) & 0x0007u));
        put(&g_m, at + 4u, OFF_SPRPTL(n));
        put(&g_m, at + 6u, (uint16_t)(SPR_BASE(n) & 0xFFFEu));
    }
    put(&g_m, COPPER_LIST + 72u, 0xFFFFu);      /* the end-of-list WAIT */
    put(&g_m, COPPER_LIST + 74u, 0xFFFEu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN | DMACON_SPREN));
    /*
     * INTO THE NEXT FIELD FIRST, and the reason is a real one rather
     * than caution: the machine's very first chipset tick is at CCK 1,
     * so frame 0's origin (0,0) is never observed and the Copper's own
     * vertical-blank reload never happens there. In frame 0 a strobed
     * Copper starts at hpos 2 instead of hpos 0 and every instruction
     * lands two colour clocks late - the eighteenth MOVE at $48, not
     * $46. The demonstration is about the reload, so it is run on a
     * field that has one.
     */
    if (drive_to(&g_m, 311u, 0x00E2u) && drive_to(&g_m, 0u, 0x0044u)) {
        CHECK(g_m.chipset.spr_pt[7] != SPR_BASE(7),
              "at hpos $44 the eighteenth MOVE has fetched IR1 and not yet executed - "
              "sprite 7's pointer is still half-written");
        if (drive_to(&g_m, 0u, 0x0046u)) {
            int all_fresh = 1;

            for (n = 0u; n < 8u; n++) {
                if (g_m.chipset.spr_pt[n] != SPR_BASE(n)) {
                    all_fresh = 0;
                }
            }
            CHECK(all_fresh,
                  "*** THE EIGHTEENTH MOVE COMPLETES AT HPOS $46 EXACTLY (4*18 - 2), "
                  "and all sixteen pointer halves are then rewritten - the manual's own "
                  "sprite_display.asm idiom, reconstructed and timed rather than "
                  "asserted");
        } else {
            CHECK(0, "the machine reached hpos $46 on line 0");
        }
    } else {
        CHECK(0, "the machine reached hpos $44 on line 0");
    }
    if (drive_to(&g_m, CTRL_LINE, 0x0040u)) {   /* [R0557 / ADR-0028 A1: was line 1] */
        int all_loaded = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_pos[n] != (uint16_t)(0x7100u + n)
                    || g_m.chipset.spr_ctl[n] != (uint16_t)(0x7200u + n)
                    || g_m.chipset.spr_pt[n] != SPR_BASE(n) + 4u) {
                all_loaded = 0;
            }
        }
        CHECK(all_loaded,
              "*** ALL EIGHT CHANNELS CONTROL-FETCH AT THEIR CONTROL-LINE SLOTS [R0557: was LINE-1], FROM THE "
              "FRESH POINTERS - CC-21's demonstration, end to end and across two "
              "engines. Not one channel read a stale structure");
    } else {
        CHECK(0, "the machine reached line 1");
    }
    {
        /*
         * THE REJECTED RIVAL, DERIVED RATHER THAN RUN: a restart at
         * (0,0) would put every channel's control fetch on LINE 0, at
         * slot A = $19 + 4n. Sprite n's own PTL is the (4 + 2n)-th
         * MOVE, completing at hpos 4(4 + 2n) - 2 = 14 + 8n. The channel
         * therefore reads a stale or half-updated pointer whenever
         * 14 + 8n > 25 + 4n, i.e. from n = 3 onwards - FIVE OF THE
         * EIGHT, in the manual's own listing. That argument alone is
         * what decided CC-21.
         */
        unsigned stale = 0u;

        for (n = 0u; n < 8u; n++) {
            unsigned ptl_done = 14u + 8u * n;
            unsigned slot_a = 25u + 4u * n;

            if (ptl_done > slot_a) {
                stale++;
            }
        }
        CHECK(stale == 5u,
              "*** THE REJECTED RIVAL, priced from this very listing: under a restart at "
              "(0,0), sprites 3,4,5,6,7 - FIVE OF EIGHT - would reach their line-0 slot "
              "A before their own pointer MOVE had completed. That is the decisive "
              "argument for the vpos 0 -> 1 boundary, and it is arithmetic, not taste");
    }
}

/* ================================================================== *
 * GROUP 7 - THE FULL STEAL TABLE (SRC-1, discharged by derivation),
 *           BOTH GRADES OF THEFT, and the DISCLOSED N-1 CORNER
 * ================================================================== */

/*
 * The design's own table, transcribed. Each row's cell list is the
 * CUMULATIVE set for that mode/DDFSTRT block at that plane count - "7
 * fully" at BPU 3 leaves BPU 2's "6 slot B" standing (the blind
 * review's N-7), so each row here spells the whole set rather than the
 * delta, which is what the model is actually asserted against.
 *
 * WHERE THE NUMBERS COME FROM, and it is not this release: R0410's own
 * frozen plane-per-cell patterns. In lores the ODD cells of an 8-CCK
 * unit carry planes 4, 2, 3, 1 and in hires the odd cells of a 4-CCK
 * unit carry planes 2 and 1, so a window anchored at DDFSTRT $30 puts
 * plane 1 on $37 at EVERY depth - node0089's "DDFSTRT = $0030 ... will
 * disable sprite 7", true unqualified - and each added plane reaches
 * one cell further down. SRC-1's apparent conflict dissolves by
 * parameterizing over BPU (F-SP12); what survives is I-9's residual,
 * because every "which sprite" answer rests on the assignment.
 */
typedef struct steal_row {
    int hires;
    uint16_t bpu;
    uint16_t ddfstrt;
    unsigned count;
    uint16_t cells[16];
    const char *what;
} steal_row_t;

static const steal_row_t k_steal_table[12] = {
    { 0, 1u, 0x0030u, 0u, { 0u },
      "*** lores $30, BPU 1: THE EMPTY SET - plane 1's cell $37 is a FREE odd "
      "position under the corrected grid, so no sprite slot is stolen at all. "
      "node0089's sentence is VACUOUS at this depth (ADR-0030's qualifier)" },
    { 0, 2u, 0x0030u, 1u, { 0x33u },
      "*** lores $30, BPU 2: $33 alone - sprite 7 loses SLOT B, and from this "
      "depth up node0089's \"this will disable sprite 7\" is EXACT and "
      "EXHAUSTIVE: a $30 window can never reach sprite 6 ($2D/$2F) at any depth" },
    { 0, 3u, 0x0030u, 1u, { 0x33u },
      "lores $30, BPU 3: THE SAME SET as BPU 2 - plane 3's cell $35 is free; "
      "the table's shape changed here and the duplicate row is deliberate "
      "(the Gate 2 C-2 statement)" },
    { 0, 4u, 0x0030u, 2u, { 0x33u, 0x31u },
      "lores $30, BPU 4: + $31 - sprite 7 fully stolen; sprite 6 still untouched" },
    { 0, 1u, 0x0018u, 3u, { 0x1Fu, 0x27u, 0x2Fu },
      "lores $18, BPU 1: $1F,$27,$2F - sprites 2,4,6 lose slot B ($37 is free); "
      "the window starts at the clamp, INSIDE the sprite region" },
    { 0, 2u, 0x0018u, 7u, { 0x1Fu, 0x27u, 0x2Fu, 0x1Bu, 0x23u, 0x2Bu, 0x33u },
      "lores $18, BPU 2: sprites 1-7 ALL lose slot B - and sprite 0 ($15/$17) "
      "sits below the clamp, structurally untouchable" },
    { 0, 3u, 0x0018u, 10u, { 0x1Fu, 0x27u, 0x2Fu, 0x1Bu, 0x23u, 0x2Bu, 0x33u,
                             0x1Du, 0x25u, 0x2Du },
      "lores $18, BPU 3: sprites 2,4,6 fully, the odd-numbered still losing B" },
    { 0, 4u, 0x0018u, 14u, { 0x1Fu, 0x27u, 0x2Fu, 0x1Bu, 0x23u, 0x2Bu, 0x33u,
                             0x1Du, 0x25u, 0x2Du, 0x19u, 0x21u, 0x29u, 0x31u },
      "*** lores $18, BPU 4: sprites 1-7 FULLY stolen and SPRITE 0 UNTOUCHED - "
      "the caption's own arithmetic, exact: 'wipe out most of the sprites' is "
      "7 of 8, and $35/$37 (free) plus $15/$17 (below the clamp) never appear" },
    { 1, 1u, 0x0030u, 1u, { 0x33u },
      "hires $30, BPU 1: $33 - sprite 7 loses slot B ($37 free)" },
    { 1, 2u, 0x0030u, 2u, { 0x33u, 0x31u },
      "hires $30, BPU 2: sprite 7 fully; sprite 6 never" },
    { 1, 1u, 0x0018u, 7u, { 0x1Bu, 0x1Fu, 0x23u, 0x27u, 0x2Bu, 0x2Fu, 0x33u },
      "hires $18, BPU 1: sprites 1-7 lose slot B on ONE plane ($37 free); "
      "sprite 0 untouchable" },
    { 1, 2u, 0x0018u, 14u, { 0x19u, 0x1Bu, 0x1Du, 0x1Fu, 0x21u, 0x23u, 0x25u,
                             0x27u, 0x29u, 0x2Bu, 0x2Du, 0x2Fu, 0x31u, 0x33u },
      "*** hires $18, BPU 2: sprites 1-7 FULLY - fourteen slots, and the "
      "figure's own caption priced it: a wide display wipes out MOST of the "
      "sprites, 7 of 8, never sprite 0" }
};

static void configure_display(am_machine_t *m, int hires, uint16_t bpu,
                              uint16_t ddfstrt, uint16_t ddfstop)
{
    open_display_window(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, ddfstrt);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, ddfstop);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0,
               (uint16_t)((hires ? BPLCON0_HIRES : 0u) | BPU(bpu)));
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_SPREN));
}

static void test_group7_the_steal_table(void)
{
    unsigned row;

    printf("test_group7_the_steal_table\n");

    for (row = 0u; row < 12u; row++) {
        uint8_t seen[16];

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        configure_display(&g_m, k_steal_table[row].hires, k_steal_table[row].bpu,
                          k_steal_table[row].ddfstrt, 0x00D0u);
        if (scan_stolen_slots(&g_m, 100u, seen)) {
            CHECK(stolen_matches(seen, k_steal_table[row].cells,
                                 k_steal_table[row].count),
                  k_steal_table[row].what);
        } else {
            CHECK(0, "the machine reached line 100's sprite region");
        }
    }

    /* Lores planes 5 and 6 land on EVEN cells only - they cost the
     * 68000 and cost the sprites nothing. */
    {
        uint8_t seen5[16];
        uint8_t seen6[16];

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        configure_display(&g_m, 0, 5u, 0x0030u, 0x00D0u);
        (void)scan_stolen_slots(&g_m, 100u, seen5);
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        configure_display(&g_m, 0, 6u, 0x0030u, 0x00D0u);
        (void)scan_stolen_slots(&g_m, 100u, seen6);
        CHECK(stolen_matches(seen5, k_steal_table[3].cells, 2u)
                  && stolen_matches(seen6, k_steal_table[3].cells, 2u),
              "*** a fifth and a sixth lores plane add EVEN cells only, so they steal "
              "from the 68000 and take nothing further from the sprites - the two "
              "thefts are on different parity classes and do not compound");
    }

    /* THE CLAMP COROLLARY (ADR-0028 D5): $18 IS the sprite region's own
     * start, so refresh, disk and audio are structurally untouchable. */
    {
        int below_clean = 1;
        uint16_t hpos;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        configure_display(&g_m, 1, 4u, 0x0000u, 0x00FFu);
        if (drive_to(&g_m, 100u, 0x0000u)) {
            for (hpos = 0u; hpos < 0x0018u; hpos++) {
                if (am_chipset_bitplane_claims(&g_m.chipset)) {
                    below_clean = 0;
                }
                (void)am_bus_elapse(&g_m.bus, 1u, &g_m.memory);
            }
        } else {
            below_clean = 0;
        }
        CHECK(below_clean,
              "*** THE CLAMP COROLLARY: DDFSTRT $0000 with four hires planes still "
              "claims nothing below $18, because F-BP9's hardware clamp IS the sprite "
              "region's own start - refresh, disk and audio are structurally beyond any "
              "DDF program's reach, whatever it writes");
    }

    /*
     * THE FLAGSHIP HALF-THEFT (the Gate 2 re-attempt's C-18; re-based
     * to BPU 2 by ADR-0030/S-4b - at BPU 1 the corrected grid steals
     * nothing): lores $30, BPU 2, which takes $33 and nothing else in
     * the sprite region - sprite 7's SLOT B.
     * The channel is starved of one word per line, and the suite
     * asserts the SHEAR precisely rather than describing it as "half".
     */
    {
        unsigned i;

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        put(&g_m, STRUCT1 + 0u, 0x6D60u);
        put(&g_m, STRUCT1 + 2u, 0x7200u);
        for (i = 0u; i < 5u; i++) {
            put(&g_m, STRUCT1 + 4u + 4u * i, (uint16_t)(0xA100u + 0x0100u * i));
            put(&g_m, STRUCT1 + 6u + 4u * i, (uint16_t)(0xB100u + 0x0100u * i));
        }
        put(&g_m, STRUCT1 + 24u, 0x0000u);
        put(&g_m, STRUCT1 + 26u, 0x0000u);
        set_pointer(&g_m, 7u, STRUCT1);
        configure_display(&g_m, 0, 2u, 0x0030u, 0x00D0u);

        if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_B(7) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
            CHECK(g_m.chipset.spr_pos[7] == 0x6D60u && g_m.chipset.spr_ctl[7] == 0x7200u,
                  "*** the control pair loads INTACT at line 1, because CC-21 puts it "
                  "structurally ABOVE the display window (lines 44-299 here) - which is "
                  "the condition the whole table rests on (the blind review's N-1)");
        } else {
            CHECK(0, "the machine reached line 1");
        }
        if (drive_to(&g_m, 114u, (uint16_t)(SLOT_B(7) + 1u))) {
            CHECK(g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
                  "*** A HALF-DENIED CHANNEL STILL LEAVES ACTIVE AT ITS VSTOP LINE - "
                  "the transition binds to slot B's POSITION, not to a fetch that never "
                  "happened. Under the rejected fetch-driven reading this channel would "
                  "never terminate and would walk memory to the frame wrap");
            CHECK(g_m.chipset.spr_pt[7] == STRUCT1 + 16u,
                  "*** THE SHEAR, PRICED EXACTLY: 8 of the structure's 14 words are read "
                  "- 2 control (above the window) + 5 slot-A data + 1 slot-A control - "
                  "and the missing six are the six slot-B words $33 took");
            CHECK(den(&g_m)->spr_datb[7] == 0x0000u,
                  "...DATB is STALE, never written once in the sprite's whole life");
            CHECK(g_m.chipset.spr_pos[7] == 0xB300u && g_m.chipset.spr_ctl[7] == 0x7200u,
                  "*** ...and the control pair it then loads is SHIFTED BY ONE WORD: POS "
                  "takes $B300, a descriptor word, while CTL keeps the value the "
                  "intact fetch left. The channel's subsequent behaviour follows the "
                  "sheared data - the deterministic rendering of \"blocked out\", and a "
                  "conventions row, not a hazard");
        } else {
            CHECK(0, "the machine reached line 114");
        }
        if (drive_to(&g_m, 1u, 0x0000u)) {
            CHECK(g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
                  "...and whatever the sheared data does with the rest of the field, it "
                  "is BOUNDED BY CC-21 CLAUSE (1): the next field starts every channel "
                  "at FETCH_CONTROL again");
        } else {
            CHECK(0, "the machine reached the next field's line 1");
        }
    }

    /*
     * THE FULLY-DENIED CHANNEL, the other grade (C-18's first half;
     * re-based to SPRITE 1 by ADR-0030/S-4b - sprite 0 is now
     * STRUCTURALLY UNDENIABLE, below the clamp, and can no longer host
     * this demonstration): lores $18 BPU 4 takes sprites 1-7 fully, so
     * sprite 1 gets nothing inside the window. It must still leave
     * ACTIVE at VSTOP, and it must stay quiet.
     */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        put(&g_m, STRUCT1 + 0u, 0x6D60u);
        put(&g_m, STRUCT1 + 2u, 0x7200u);
        set_pointer(&g_m, 1u, STRUCT1);
        configure_display(&g_m, 0, 4u, 0x0018u, 0x00D0u);
        if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_B(1) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
            CHECK(g_m.chipset.spr_pos[1] == 0x6D60u
                      && g_m.chipset.spr_state[1]
                         == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
                  "a FULLY-denied configuration still loads its control pair at line 1, "
                  "above the window");
        } else {
            CHECK(0, "the machine reached line 1");
        }
        if (drive_to(&g_m, 114u, (uint16_t)(SLOT_B(1) + 1u))) {
            CHECK(g_m.chipset.spr_state[1] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART
                      && g_m.chipset.spr_pos[1] == 0x6D60u
                      && g_m.chipset.spr_ctl[1] == 0x7200u
                      && g_m.chipset.spr_pt[1] == STRUCT1 + 4u,
                  "*** A FULLY-DENIED CHANNEL LEAVES ACTIVE AT ITS VSTOP LINE WITH "
                  "POS/CTL UNCHANGED and stays completely quiet - not one word read "
                  "inside the window, not one pointer byte moved, and the state machine "
                  "still arrives where the beam says it should");
        } else {
            CHECK(0, "the machine reached line 114");
        }
    }

    /*
     * THE DISCLOSED CORNER (the blind review's N-1). Everything above
     * presupposes the VERTICAL gate, and CC-21 puts the control fetch
     * on line 1, structurally above the manual's own window. But
     * DIWSTRT's vertical start is eight bits and 0 and 1 are legal
     * values: a program that opens the window from line 0 can deny the
     * CONTROL FETCH ITSELF [R0557 / ADR-0028 A1: the control line, was line 1]. Disclosed, rowed, and asserted here
     * as its own case rather than discovered later.
     *
     * DIWSTRT $0081 / DIWSTOP $3C41 - vertical start 0, and F-BP7's
     * complement rule forces V8 = 1 on the stop half, so the window is
     * lines 0..315 and never closes inside a 312-line PAL frame.
     */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        put(&g_m, STRUCT1 + 0u, 0x6D60u);
        put(&g_m, STRUCT1 + 2u, 0x7200u);
        set_pointer(&g_m, 7u, STRUCT1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x3C41u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0030u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(2));   /* re-based: BPU 1 steals nothing now (S-4b) */
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_SPREN));
        if (drive_to(&g_m, CTRL_LINE, (uint16_t)(SLOT_B(7) + 1u))) {   /* [R0557 / ADR-0028 A1: was line 1] */
            CHECK(g_m.chipset.spr_pos[7] == 0x6D60u && g_m.chipset.spr_ctl[7] == 0x0000u
                      && g_m.chipset.spr_pt[7] == STRUCT1 + 2u,
                  "*** THE DISCLOSED CORNER: a window opened from line 0 DENIES THE "
                  "CONTROL FETCH itself [R0557: was LINE-1] - POS loads, CTL stays at its reset 0, "
                  "and only one word is read");
            CHECK(g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
                  "...the channel still sequences out of FETCH_CONTROL, because slot "
                  "B's position passed");
        } else {
            CHECK(0, "the machine reached line 1");
        }
        if (drive_to(&g_m, 311u, 0x00E2u)) {
            CHECK(g_m.chipset.spr_pt[7] == STRUCT1 + 408u
                      && den(&g_m)->spr_datb[7] == 0x0000u,
                  "*** ...and with CTL at 0 the channel's VSTOP is 0, so from VSTART 109 "
                  "it STREAMS ONE STALE WORD PER LINE to the end of the field - 203 "
                  "lines, 203 words, DATB never written once");
        } else {
            CHECK(0, "the machine reached line 311");
        }
        if (drive_to(&g_m, 1u, 0x0000u)) {
            CHECK(g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
                  "*** ...and the streaming is BOUNDED BY CC-21 CLAUSE (1), which is why "
                  "the corner is a disclosed behaviour and not a hazard: no memory is "
                  "written, nobody is denied, and the field restart ends it");
        } else {
            CHECK(0, "the machine reached the next field's line 1");
        }
    }
}

/* ================================================================== *
 * GROUP 8 - THE RESTART, AND THE NULL SPRITE'S QUIET FIELD
 * ================================================================== */
static void test_group8_restart_and_null_sprite(void)
{
    unsigned n;

    printf("test_group8_restart_and_null_sprite\n");

    /*
     * THE NULL SPRITE. node00C2 states the REQUIREMENT - "all eight
     * sprite pointers must be initialized to either a real sprite or a
     * safe null sprite", because "an uninitialized sprite could cause
     * spurious sprite video to appear" - and node02D2's own listing
     * gives the FORM: one all-zero longword. Under CC-21 it is safe
     * twice over, and this is the assertion of that.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    put(&g_m, NULL_SPRITE + 0u, 0x0000u);
    put(&g_m, NULL_SPRITE + 2u, 0x0000u);
    for (n = 0u; n < 8u; n++) {
        set_pointer(&g_m, n, NULL_SPRITE);
    }
    enable_sprites(&g_m);
    if (drive_to(&g_m, CTRL_LINE, 0x0040u)) {   /* [R0557 / ADR-0028 A1: was line 1] */
        int all_loaded = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_pt[n] != NULL_SPRITE + 4u
                    || g_m.chipset.spr_state[n]
                       != (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART) {
                all_loaded = 0;
            }
        }
        CHECK(all_loaded,
              "the null sprite's one all-zero longword loads at line 1, into all eight "
              "channels at once");
    } else {
        CHECK(0, "the machine reached line 1");
    }
    if (drive_to(&g_m, 311u, 0x00E2u)) {
        int quiet = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_pt[n] != NULL_SPRITE + 4u
                    || den(&g_m)->spr_data[n] != 0u || den(&g_m)->spr_datb[n] != 0u
                    || den(&g_m)->spr_armed[n] != 0u) {
                quiet = 0;
            }
        }
        CHECK(quiet,
              "*** AND THE FIELD STAYS QUIET: VSTART 0 is below every evaluation point "
              "from line 1 on, so eight null sprites cost TWO fetches each per field "
              "and nothing else - not one data word, not one armed channel. Sixteen "
              "colour clocks of an entire frame");
    } else {
        CHECK(0, "the machine reached line 311");
    }

    /* ---- the restart reaches ALL EIGHT, whatever state they are in --- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (n = 0u; n < 8u; n++) {
        /* Channel n: VSTART 100 + n, VSTOP 400 - every one of them
         * ACTIVE and mid-sprite when the field ends. */
        put(&g_m, SPR_BASE(n) + 0u, (uint16_t)(((100u + n) & 0xFFu) << 8));
        put(&g_m, SPR_BASE(n) + 2u, 0x9002u);   /* EV7-0 $90, EV8 = 1 -> VSTOP 400 */
        set_pointer(&g_m, n, SPR_BASE(n));
    }
    enable_sprites(&g_m);
    if (drive_to(&g_m, 311u, 0x00E2u)) {
        int all_active = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_state[n] != (uint8_t)AM_CHIPSET_SPR_ACTIVE) {
                all_active = 0;
            }
        }
        CHECK(all_active,
              "eight channels, all ACTIVE and all mid-sprite at the last line of the "
              "field (VSTOP 400 is off the bottom of a 312-line frame)");
    } else {
        CHECK(0, "the machine reached line 311");
    }
    if (drive_to(&g_m, 1u, 0x0000u)) {
        int all_reset = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_state[n]
                    != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
                all_reset = 0;
            }
        }
        CHECK(all_reset,
              "*** CC-21 CLAUSE (1) REACHES ALL EIGHT AT ONCE, at the vpos 0 -> 1 "
              "boundary and before line 1's own slots - which is what makes the field "
              "restart a property of the field rather than of any one channel");
    } else {
        CHECK(0, "the machine reached the next field's line 1");
    }
    CHECK(am_chipset_custom_write(&g_m.chipset, AM_CHIPSET_CUSTOM_DMACON,
                                  DMACON_SPREN) == AM_OK,
          "and SPREN clears again, leaving the registers exactly as they stood "
          "(node00BE - nothing is cleared by turning DMA off)");

    /*
     * IS CLAUSE (1) ITSELF GATED BY DMACON? The specification says "all
     * channels", unqualified, and the model reads that literally: the
     * restart runs AHEAD of the enable gate, on exactly the precedent
     * ADR-0027 established for the Copper's own vertical-blank reload -
     * the beam counter is not one of the channels DMAEN enables
     * (F-AG5's Table 7-6 enumerates what it is), so a field boundary is
     * not something SPREN can switch off. It is an OBSERVABLE choice -
     * a program that disables sprite DMA across a wrap and re-enables
     * it later resumes at FETCH_CONTROL rather than mid-sprite - so it
     * is asserted here rather than left implicit.
     */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    for (n = 0u; n < 8u; n++) {
        put(&g_m, SPR_BASE(n) + 0u, 0x6400u);   /* VSTART 100 */
        put(&g_m, SPR_BASE(n) + 2u, 0x9002u);   /* VSTOP 400 - never reached */
        set_pointer(&g_m, n, SPR_BASE(n));
    }
    enable_sprites(&g_m);
    if (drive_to(&g_m, 200u, 0x0040u)) {
        int all_active = 1;

        for (n = 0u; n < 8u; n++) {
            if (g_m.chipset.spr_state[n] != (uint8_t)AM_CHIPSET_SPR_ACTIVE) {
                all_active = 0;
            }
        }
        CHECK(all_active, "eight channels are ACTIVE at line 200");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);   /* CLR SPREN */
        if (drive_to(&g_m, 1u, 0x0000u)) {
            int all_reset = 1;

            for (n = 0u; n < 8u; n++) {
                if (g_m.chipset.spr_state[n]
                        != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
                    all_reset = 0;
                }
            }
            CHECK(all_reset,
                  "*** CC-21 CLAUSE (1) IS NOT GATED BY DMACON: the field restart "
                  "reaches all eight channels with SPREN CLEAR, exactly as the Copper's "
                  "vertical-blank reload runs whatever DMACON holds. The gate freezes a "
                  "channel AT ITS SLOTS (C-17); a field boundary is not a slot");
        } else {
            CHECK(0, "the machine reached the next field's line 1");
        }
    } else {
        CHECK(0, "the machine reached line 200");
    }
}

/* ================================================================== *
 * GROUP 9 - PRIORITY AND DETERMINISM: sprites deny nobody, write no
 *           memory, and two machines stay byte-identical for a frame
 * ================================================================== */
static void busy_machine(am_machine_t *m)
{
    unsigned n;
    unsigned i;

    (void)compose(m);
    for (n = 0u; n < 8u; n++) {
        put(m, SPR_BASE(n) + 0u, (uint16_t)((100u + 8u * n) << 8));
        put(m, SPR_BASE(n) + 2u, (uint16_t)((110u + 8u * n) << 8));
        for (i = 0u; i < 10u; i++) {
            put(m, SPR_BASE(n) + 4u + 2u * i, (uint16_t)(0x1000u + 0x10u * n + i));
        }
        put(m, SPR_BASE(n) + 24u, 0x0000u);
        put(m, SPR_BASE(n) + 26u, 0x0000u);
        set_pointer(m, n, SPR_BASE(n));
    }
    put(m, COPPER_LIST + 0u, OFF_BPL1MOD);  put(m, COPPER_LIST + 2u, 0x4711u);
    put(m, COPPER_LIST + 4u, 0xFFFFu);      put(m, COPPER_LIST + 6u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    open_display_window(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(3));
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTL, 0x4000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL2PTL, 0x4800u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL3PTL, 0x5000u);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN));
}

static void test_group9_priority_and_determinism(void)
{
    unsigned line;

    printf("test_group9_priority_and_determinism\n");

    /* ---- sprites write no memory, and delay nobody ---- */
    busy_machine(&g_a);
    busy_machine(&g_b);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);   /* CLR SPREN on b */
    (void)am_bus_settle(&g_a.bus, &g_a.memory);
    (void)am_bus_settle(&g_b.bus, &g_b.memory);
    for (line = 0u; line < FRAME_LINES; line++) {
        (void)am_bus_elapse(&g_a.bus, 227u, &g_a.memory);
        (void)am_bus_elapse(&g_b.bus, 227u, &g_b.memory);
    }
    CHECK(memcmp(g_a.memory.chip, g_b.memory.chip, sizeof(g_a.memory.chip)) == 0,
          "*** SPRITE DMA WRITES NO MEMORY: a whole frame of eight active channels "
          "leaves chip RAM byte-identical to the same frame with SPREN clear. The "
          "channels read, and everything they produce is register state");
    CHECK(g_a.chipset.cop_pc == g_b.chipset.cop_pc
              && g_a.chipset.bpl_pt[0] == g_b.chipset.bpl_pt[0],
          "*** ...and it DELAYS NOBODY: the Copper's program counter and the fetch "
          "engine's pointer end the frame at exactly the same places with sprite DMA on "
          "as with it off. The sprite slots are ODD (F-SP1), so they were never the "
          "68000's or the Copper's to lose - which is why ADR-0028 D4 changed neither "
          "the arbiter, nor steal_wait, nor the trace");
    CHECK(g_a.chipset.spr_pt[0] != SPR_BASE(0) && g_b.chipset.spr_pt[0] == SPR_BASE(0),
          "...and the frame really did fetch on the one machine and not on the other");

    /* ---- a CPU access costs the same either way ---- */
    {
        uint64_t cost_on;
        uint64_t cost_off;
        uint16_t value = 0u;
        uint64_t mark;

        if (drive_to(&g_a, 100u, 0x0018u) && drive_to(&g_b, 100u, 0x0018u)) {
            mark = g_a.timing.cck;
            (void)am_memory_read16(&g_a.memory, 0x00001000u, &value);
            (void)am_bus_settle(&g_a.bus, &g_a.memory);
            cost_on = g_a.timing.cck - mark;

            mark = g_b.timing.cck;
            (void)am_memory_read16(&g_b.memory, 0x00001000u, &value);
            (void)am_bus_settle(&g_b.bus, &g_b.memory);
            cost_off = g_b.timing.cck - mark;

            CHECK(cost_on == cost_off,
                  "*** A CPU CHIP-RAM ACCESS COSTS EXACTLY THE SAME with eight sprite "
                  "channels running as with none - the parity rule doing its work: "
                  "\"the 68000 uses only the even-numbered memory access cycles\" "
                  "(F-6), and every sprite slot is odd");
        } else {
            CHECK(0, "both machines reached line 100");
        }
    }

    /* ---- two machines, one frame, byte-identical ---- */
    busy_machine(&g_a);
    busy_machine(&g_b);
    CHECK(machine_state_equal(&g_a, &g_b),
          "two identically configured machines start byte-identical");
    (void)am_bus_settle(&g_a.bus, &g_a.memory);
    (void)am_bus_settle(&g_b.bus, &g_b.memory);
    for (line = 0u; line < FRAME_LINES; line++) {
        (void)am_bus_elapse(&g_a.bus, 227u, &g_a.memory);
        (void)am_bus_elapse(&g_b.bus, 227u, &g_b.memory);
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and byte-identical after a WHOLE SPRITE-ACTIVE PAL FRAME - 312 lines, "
          "70,824 colour clocks, eight channels, three bitplanes and a Copper list. The "
          "chipset memcmp covers all FIFTY-SIX new fields for nothing, which is exactly "
          "why ADR-0028 D1 refused to let any of them be a pointer");
    CHECK(g_a.chipset.spr_state[3] != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL
              || g_a.chipset.spr_pt[3] != SPR_BASE(3),
          "...and the frame really did drive the state machines: channel 3 is not where "
          "it started");

    /*
     * THE CASUALTY SWEEP'S OWN SHAPE, kept as a regression guard
     * (ADR-0028's C-7 prediction, measured at Gate 3). Arming eight
     * SPRITE channels on pointer 0 while the beam is still on LINE 0 -
     * which is what test_agnus_skeleton's two live DMACON sites do -
     * moves `spr_state` and no other SPRITE state, because CC-21 clause
     * (2) suppresses every fetch there. No sprite pointer moves, no
     * sprite register is written, no memory is read into a sprite
     * latch. That is why the sweep needed no repair, and this assertion
     * is what would notice if it ever stopped being true.
     *
     * THE COMMENT IS AMENDED AT R0413 AND THE PREDICATE IS NOT, because
     * only the comment's scope was ever wrong. It used to say `spr_state`
     * moves "and NOTHING ELSE", which was a claim about the whole
     * machine and stopped being true the moment audio DMA existed:
     * DMACON := $FFFF also sets AUD3-AUD0, so on this very line the four
     * audio channels leave idle, are served at their own slots
     * ($0D-$13, all below the sprite region), read a word from address 0
     * each, advance four pointers, write four AUDxDAT latches and raise
     * four latch interrupts (INTREQ bits 7-10). None of that is sprite
     * state, which is what the loop below inspects and all this
     * assertion ever meant.
     */
    {
        unsigned q;
        int quiet = 1;
        int moved = 0;

        CHECK(compose(&g_a) == AM_OK, "a machine composes");
        chip_write(&g_a, AM_CHIPSET_CUSTOM_DMACON, 0xFFFFu);
        if (drive_to(&g_a, 0u, 0x0040u)) {
            for (q = 0u; q < 8u; q++) {
                if (g_a.chipset.spr_pt[q] != 0u || g_a.chipset.spr_pos[q] != 0u
                        || g_a.chipset.spr_ctl[q] != 0u
                        || den(&g_a)->spr_data[q] != 0u
                        || den(&g_a)->spr_datb[q] != 0u
                        || den(&g_a)->spr_armed[q] != 0u) {
                    quiet = 0;
                }
                if (g_a.chipset.spr_state[q]
                        != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) {
                    moved++;
                }
            }
            /* [R0557 / ADR-0028 A1, CC-21 rev 2 clause (2): the engine does NOTHING on line 0, the state included, so no channel
             * moves out of FETCH_CONTROL there. Was: `moved > 0` - the predicted casualty was a state transition on line 0.] */
            CHECK(quiet && moved == 0,
                  "*** DMACON := $FFFF ON LINE 0 - the shape of the two live DMACON "
                  "sites in test_agnus_skeleton - arms all eight channels on pointer 0 "
                  "and moves NOTHING [R0557: was \"ONLY `spr_state`\"]: not one sprite pointer, not one sprite "
                  "register, not one state, not one byte of memory into a sprite latch. CC-21 rev 2 clause "
                  "(2) is what keeps eight channels from walking chip RAM from address 0 "
                  "[R0557: and from changing state on line 0]");
        } else {
            CHECK(0, "the machine reached hpos $40 on line 0");
        }
    }
}

int main(void)
{
    printf("=== R0412 Sprite DMA - the eight fixed-slot channels, the machine's first "
           "fixed-grid DMA client ===\n\n");

    test_group1_registers();
    printf("\n");
    test_group2_slots_and_control_fetch();
    printf("\n");
    test_group3_the_spaceship();
    printf("\n");
    test_group4_reuse_and_zero_height();
    printf("\n");
    test_group5_the_gate();
    printf("\n");
    test_group6_the_field_restart();
    printf("\n");
    test_group7_the_steal_table();
    printf("\n");
    test_group8_restart_and_null_sprite();
    printf("\n");
    test_group9_priority_and_determinism();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
