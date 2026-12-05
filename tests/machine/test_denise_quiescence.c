/*
 * test_denise_quiescence.c
 *
 * Host-Side Automated Validation for R0433 - Real-Time Fidelity
 * Recovery, RTF-3's second release: THE DENISE QUIESCENCE GATE
 * (ADR-0042, RATIFIED by Francesco 2026-09-04, as it stands after Gate
 * 2 attempt 2). Same tiny, dependency-free [PASS]/[FAIL] style as every
 * other test file here.
 *
 * WHAT IS UNDER TEST, and why this suite does not look like the others.
 * R0433 changes NOTHING a program can observe. Its whole content is an
 * EQUIVALENCE: on a colour clock whose serializers are dry, whose six
 * histories are all zero and whose eight sprite converters are unarmed,
 * unloaded and holding nothing, every step of the per-period pipeline
 * produces a CONSTANT that the steps which are kept write anyway. A
 * suite that asserted new behaviour would therefore be asserting the
 * wrong thing. This one tries to FALSIFY the equivalence instead, with
 * three instruments:
 *
 *   1. THE DENISE-STATE GOLDEN (ADR-0042 D4, the release's specified
 *      artifact). Twenty-three deterministic scenarios; per colour
 *      clock a record of cck, clxdat, den_hold, den_units, den_out,
 *      den_sr_left, the eight spr_out and the eight spr_sr_left; per
 *      line, at the publication instant, a record of den_done_vpos,
 *      den_done_units and the THREE PUBLISHED BUFFERS over
 *      den_done_units entries, read through ADR-0037 D5's own accessor.
 *      The files under tests/machine/frozen/ were GENERATED FROM THE
 *      UNMODIFIED ENGINE, in their own commit whose parent is the last
 *      commit before any engine edit, and every later build must
 *      reproduce them BYTE FOR BYTE. That is the whole proof, and it is
 *      a proof the implementation cannot influence: the oracle is a set
 *      of files written by the code the change replaces.
 *
 *   2. THE INVARIANTS, PER FLAG (ADR-0042 D1, Gate 2 attempt 2's
 *      C-2/C-3). The two flags DIFFER IN KIND and their obligations
 *      differ with them:
 *        - SAFETY, for both, at EVERY recorded inter-tick instant: a
 *          flag of 1 implies its predicate. This is what the
 *          equivalence rests on - the gate must never skip work that
 *          would have changed state.
 *        - LIVENESS for den_pf_quiet at EVERY recorded inter-tick
 *          instant: it is re-derived at the end of every tick and is
 *          therefore a PURE FUNCTION of current state.
 *        - LIVENESS for den_spr_quiet only at the instant FOLLOWING an
 *          hpos == 0 tick: it is a function of the machine's
 *          TRAJECTORY, late by at most one line, and asserting it
 *          anywhere else would be asserting something the design
 *          deliberately does not promise.
 *      The predicates are computed HERE, from state the engine holds
 *      for its own reasons, and never read out of the flags.
 *
 *   3. THE PLACEMENT CONTRACT AND THE NAMED CASES of obligations 3 to
 *      7: after the last converter finishes mid-line the sprite flag
 *      STAYS 0 until the next line boundary (no golden can see this -
 *      a re-derivation moved to every clock produces identical
 *      pixels); both flags read 1 immediately after am_chipset_reset,
 *      with no colour clock in between; CLXDAT's $0001 and its re-set
 *      after a read; the two resume paths and the two sprite
 *      witnesses.
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   - ADR-0042 D1's PREDICATES, spelled here in the test's own words.
 *   - THE PRE-CHANGE ENGINE ITSELF, frozen into the goldens.
 *   - THE MANUAL'S OWN LISTINGS: node02CC lores_playfield.asm, node02CD
 *     hires_playfield.asm (both LOF arms), node02D1 HAM_playfield.asm
 *     and node02D3 sprite_move.asm's own limits on node02D2's
 *     sprite_display.asm - run as PROGRAMS on the model's own 68000.
 *     Nothing in those five programs was authored here.
 *
 * WHAT THIS SUITE DELIBERATELY DOES NOT DO: it does not modify, wrap or
 * re-run test_denise_playfield.c, test_denise_sprites.c,
 * test_denise_collisions.c or test_interlace_timing.c. ADR-0042's
 * Constraints put them out of bounds, and their 1,100-odd checks are
 * evidence precisely because this release does not touch them; `verify`
 * runs them.
 *
 * TWO MODES:
 *
 *   test_denise_quiescence --generate <dir>
 *       writes <dir>/denise_state_<stem>.golden for every scenario and
 *       exits 0. Used ONCE, from the pre-change build, to create the
 *       frozen files - and used again to prove the generator's own
 *       determinism by generating twice and diffing.
 *
 *   test_denise_quiescence
 *       the mode `verify` runs: every scenario replayed and compared
 *       byte for byte against the frozen file, plus the assertion
 *       groups G2..G8.
 *
 * PAL IS THE PROFILE THROUGHOUT except where a scenario names NTSC.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Denise.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if !defined(AM_R0433_PREGATE)
static int g_failures = 0;
#endif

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
 * The register map, spelled here rather than imported: a test that
 * takes its oracle from the implementation proves nothing. node0060's
 * own address table and node0022's own BPLCON0 map.
 * ------------------------------------------------------------------ */
#define DMACON_SET   0x8000u
#define DMACON_DMAEN 0x0200u          /* F-AG5 Table 7-6 bit 9  */
#define DMACON_BPLEN 0x0100u          /* bit 8                  */
#define DMACON_COPEN 0x0080u          /* bit 7                  */
#define DMACON_SPREN 0x0020u          /* bit 5                  */

#define BPLCON0_HIRES 0x8000u
#define BPLCON0_HOMOD 0x0800u
#define BPLCON0_DBLPF 0x0400u
#define BPLCON0_LACE  0x0004u
#define BPU(n)        ((uint16_t)((unsigned)(n) << 12))

#define BPLCON2_PF2PRI 0x0040u
#define BPLCON2_OF(pf2pri, pf2p, pf1p) \
    ((uint16_t)(((pf2pri) ? BPLCON2_PF2PRI : 0u) \
                | ((unsigned)(pf2p) << 3) | (unsigned)(pf1p)))

#define SPRCTL_ATT 0x0080u

/* node0025's CLXCON map, transcribed. */
#define CLX_ENSP(k)  ((uint16_t)(1u << (12u + (unsigned)(k))))
#define CLX_ENBP(i)  ((uint16_t)(1u << (5u + (unsigned)(i))))
#define CLX_MVBP(i)  ((uint16_t)(1u << ((unsigned)(i) - 1u)))
#define CLX_PF1_PF2  ((uint16_t)0x0001u)

/* Copper MOVE destinations are OFFSETS (IR1 bits 8-1, F-CP2). */
#define OFF_COLOR00  0x0180u
#define OFF_BPL1DAT  0x0110u

#define LINE_CCK     227u
#define FRAME_LINES  312u

/* Chip-RAM layout, disjoint from every program image below. */
#define COPPER_PARK  0x00002800u
#define COPPER_LIST  0x00002000u
#define PLANE_BASE   0x00030000u
#define SHIP_STRUCT  0x00025000u

/* The reset posture the listings boot from - R0426's own loader. */
#define INITIAL_SSP  0x00020000u
#define PROGRAM_BASE 0x00010000u
#define HALT_ADDR    0x0001F000u

/* One machine, static: am_machine_t is 1.3 MB and this file allocates
 * nothing (the coding standard's rule, checked by
 * tests/check_no_dynamic_allocation.sh for src/ and honoured here). */
static am_machine_t g_m;

/* ------------------------------------------------------------------ *
 * Machine helpers - the three Denise suites' own idioms, so that a
 * scenario written here and a group written there drive the machine
 * identically.
 * ------------------------------------------------------------------ */
static int compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m) == AM_OK;
}

static int compose_ntsc(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    if (am_machine_init_with_profile(m, &am_machine_profile_a500_ntsc) != AM_OK) {
        return 0;
    }
    return am_machine_reset(m) == AM_OK;
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/* One BYTE into chip RAM - node02D3's own access shape: sprite_move.asm
 * writes VSTART, the POS byte and VSTOP as bytes. */
static void put_byte(am_machine_t *m, uint32_t address, uint8_t value)
{
    uint16_t word = 0u;
    uint32_t even = address & ~1u;

    (void)am_memory_storage_read16(&m->memory, even, &word);
    if ((address & 1u) != 0u) {
        word = (uint16_t)((word & 0xFF00u) | value);
    } else {
        word = (uint16_t)((word & 0x00FFu) | ((uint16_t)value << 8));
    }
    (void)am_memory_storage_write16(&m->memory, even, word);
}

/* Machine time advances ONLY through the bus (ADR-0013 D1 / 3(d));
 * nothing here writes timing.hpos or timing.vpos. */
static int elapse1(am_machine_t *m)
{
    return am_bus_elapse(&m->bus, 1u, &m->memory) == AM_OK;
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE) - the
 * R0411 idiom every chipset suite since has used, and it matters here
 * as much as anywhere: a Copper running from PC 0 through whatever chip
 * RAM holds could MOVE into the registers under test.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static int drive_to(am_machine_t *m, uint16_t vpos, uint16_t hpos)
{
    uint32_t guard = 4u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.vpos == vpos && m->timing.hpos == hpos) {
            return 1;
        }
        if (!elapse1(m)) {
            return 0;
        }
    }
    return 0;
}

static uint16_t chip_clx(am_machine_t *m)
{
    uint16_t value = 0xEEEEu;

    if (am_chipset_custom_read_effect(&m->chipset, AM_CHIPSET_CUSTOM_CLXDAT,
                                      &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

/* node0023's own order: BPL2DAT..BPL6DAT are plain stores and only
 * BPL1DAT triggers the parallel-to-serial conversion, "indicating the
 * completion of all bitplanes for that word" (F-DN5). */
static void load_latches(am_machine_t *m, const uint16_t w[6])
{
    unsigned i;

    for (i = 5u; i >= 1u; i--) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1DAT + i), w[i]);
    }
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1DAT, w[0]);
}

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

static void disarm_sprite(am_machine_t *m, unsigned n)
{
    uint8_t base = (uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * n);

    chip_write(m, (uint8_t)(base + 1u), 0x0000u);
}

/*
 * THE STAGE every register-driven scenario runs on: a freshly composed
 * machine, the Copper parked, the display window WIDE OPEN (DIWSTRT
 * $0000 = HSTART 0 / VSTART 0, DIWSTOP $00FF = HSTOP 511 and VSTOP 0
 * with V8 forced to /V7 = 1, i.e. line 256 - F-DN8), a palette, and the
 * beam settled at line 100's boundary. The three Denise suites' own
 * `stage`, with their own values.
 */
static void stage(am_machine_t *m, uint16_t bplcon0)
{
    unsigned i;

    (void)compose(m);
    park_the_copper(m);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000. HSTART 0 never matches Denise's counter (2..455),
     * so the window never opened. HSTART = AM_DEN_PICTURE_END_P keeps it WIDE OPEN: on every line the gate's clear and the HSTART match
     * fall on the same position, the clear first, so every period from the first match on is in window (HSTOP 511 never matches). */
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, bplcon0);
    for (i = 0u; i < 32u; i++) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + i),
                   (uint16_t)(0x0100u + 0x11u * i));
    }
    (void)drive_to(m, 100u, 0u);
}

/* A six-plane word set carrying `code` in every one of the sixteen
 * pixels - the three suites' own code_word. */
static void code_word(uint16_t w[6], unsigned code)
{
    unsigned i;

    for (i = 0u; i < 6u; i++) {
        w[i] = (((code >> i) & 1u) != 0u) ? 0xFFFFu : 0x0000u;
    }
}

/* ------------------------------------------------------------------ *
 * THE TWO PREDICATES, in the test's own words (ADR-0042 D1).
 *
 * Computed from state the engine holds for its OWN reasons - the
 * serializers' counter, the held output latch, the six history words,
 * the eight arm flags, the eight converter counters and the eight held
 * codes - and never from the flags themselves. That is what makes the
 * safety check an independent oracle rather than a tautology.
 *
 * The den_out term of the playfield predicate is REDUNDANT DEFENCE and
 * is written anyway (D1's C-4): den_hist[i] bit 0 IS the last den_out
 * bit, so six zero histories already imply a zero den_out at every
 * inter-tick instant. It is spelled because a reader who does not carry
 * that implication must still be able to check the flag against the
 * predicate.
 * ------------------------------------------------------------------ */
static int oracle_pf_quiet(const am_chipset_t *c)
{
    /* R0551 / ADR-0037 A1 (D7-A1): the history is retired (den_hist stays, unwritten, R-DNHIST-REF); the predicate's third term is now
     * "no word pending" - den_dl.n == 0 - and the den_out term is no longer redundant (with no history, den_out can hold a word's last
     * bit for the clock after its last shift). den_sr_left is the larger of the two parities' counts. */
    if (c->den_sr_left != 0u || c->den_out != 0u) {
        return 0;
    }
    return c->den_dl.n == 0u;
}

static int oracle_spr_quiet(const am_chipset_t *c)
{
    unsigned n;

    for (n = 0u; n < 8u; n++) {
        if (c->spr_armed[n] != 0u || c->spr_sr_left[n] != 0u
                || c->spr_out[n] != 0u) {
            return 0;
        }
    }
    return 1;
}

/*
 * THE TWO FLAGS, READ THROUGH TWO ACCESSORS, AND THE PRE-GATE BUILD.
 *
 * The goldens this suite checks against were generated from the engine
 * as it stood BEFORE the gate existed - an engine in which
 * `am_chipset_t` has neither field. That generation has to be
 * REPRODUCIBLE by anyone, or the central oracle of the release is a set
 * of files nobody can re-derive (Manifest Sec 7.3: Reproducibility). So
 * this file compiles in two configurations, and the only difference
 * between them is the two accessors below:
 *
 *   cc -DAM_R0433_PREGATE ... test_denise_quiescence.c   (at the
 *       goldens' parent commit) - the flags read 1, and CHECK MODE
 *       REFUSES TO RUN. --generate works.
 *   the ordinary build - the flags are the fields, and every mode
 *       works.
 *
 * The record stream cannot differ between the two: both accessors are
 * READ-ONLY, no caller of either writes machine state, and no
 * check-mode group runs under --generate. That is the whole argument,
 * and it is checkable by reading their call sites.
 *
 * They return 1 and not R0432's 0 because 1 is the HONEST value for an
 * engine that has no gate - it always ran the path a quiescent engine
 * would have skipped - and because nothing asserts on it: check mode,
 * which is the only mode that reads a flag for anything but a record it
 * does not write, returns 2 under the macro and says why.
 */
static int pf_quiet(const am_chipset_t *c)
{
#if defined(AM_R0433_PREGATE)
    (void)c;
    return 1;
#else
    return c->den_pf_quiet != 0u;
#endif
}

static int spr_quiet(const am_chipset_t *c)
{
#if defined(AM_R0433_PREGATE)
    (void)c;
    return 1;
#else
    return c->den_spr_quiet != 0u;
#endif
}

/*
 * R0446 (ADR-0054 D4) - THE SYNCED VIEW, and it reads as one at every
 * site: `pf_quiet(synced(&g_m))` says, in the expression itself, that
 * the flag is read AFTER the pending run has been replayed.
 *
 * Since the deferred Denise, den_tick's per-clock work runs at the first
 * OBSERVATION after its clock. A program cannot tell - every path it can
 * read flushes internally - but this suite is the sharpest case of the
 * population D4 puts outside that contract: it reads the two quiescence
 * FLAGS, which are derived state no register can see, and under deferral
 * a landing is LOGGED rather than executed, so an unsynced assertion
 * would read den_pf_quiet ONE FLUSH TOO EARLY.
 *
 * A sync is OBSERVATIONALLY NEUTRAL (D1: replaying [a,b) then [b,c) is
 * replaying [a,c)), which is the whole reason the twenty-four
 * denise_state_* goldens are NOT regenerated: they came from the
 * PER-CLOCK engine, and a value that reproduces after a sync is the
 * value the per-clock engine held at that instant.
 *
 * [R0580 (RULE CHANGED; specs/right_edge.txt RE-5.2, RE-10.2; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico
 * (Recommended)"): THREE of the twenty-four ARE regenerated - denise_state_idle100, _clxidle and _window - with --generate from the
 * R0580 build. Every differing record is a per-clock record whose ONLY differing field is clxdat, $1 -> $0 (31,200, 323 and 353
 * records): the reset window DIWSTRT = DIWSTOP = 0 was open under the interval rule and its continuous PF1-PF2 bit stood from reset's
 * own twenty colour clocks until a read; under A3 HSTART 0 never matches Denise's counter, the reset window is closed and the bit never
 * sets. No per-line record (colour, code, sprites) changed in any golden; the other twenty-one are byte-identical (measured,
 * gate3_implementation_notes.txt). The window scenario's script is kept as frozen.]
 */
static const am_chipset_t *synced(am_machine_t *m)
{
    (void)am_chipset_denise_sync(&m->chipset);
    return &m->chipset;
}


/* ------------------------------------------------------------------ *
 * THE RECORDS (ADR-0042 D4's two kinds, in D4's own field order).
 *
 * PER COLOUR CLOCK:
 *   cck clxdat den_hold den_units den_out den_sr_left
 *   spr_out[0..7] spr_sr_left[0..7]
 *
 * PER LINE, at the publication instant:
 *   L cck den_done_vpos den_done_units | <colour> | <code> | <sprites>
 *
 * Lower-case hex, single spaces, no padding, no prefix. The first field
 * discriminates: a per-line record begins with `L`, a per-clock record
 * with a hex digit.
 *
 * THE THREE PUBLISHED BUFFERS ARE RUN-LENGTH ENCODED, `value*count` per
 * run, maximal runs, left to right. This is LOSSLESS AND CANONICAL - a
 * sequence has exactly one maximal-run encoding, so two encodings are
 * identical if and only if the two buffers are - and it is what keeps
 * the artifact proportionate: an idle line is one run of 908 rather
 * than 908 numbers, and the 100-frame idle scenario's 31,200 published
 * lines cost kilobytes instead of gigabytes. A displayed line is
 * encoded exactly as densely as it deserves. The buffers are read
 * through am_chipset_display_line, ADR-0037 D5's own accessor, so the
 * golden checks the PUBLISHED contract and not a raw array.
 * ------------------------------------------------------------------ */
#define RECORD_MAX 65536

static char g_record[RECORD_MAX];
static char g_golden_line[RECORD_MAX];

/* Every field goes through one of these two, so no format string in
 * this file can outrun the buffer. A truncated record would be a
 * SILENT golden change; the guard stops one field short and the
 * comparison then fails loudly, which is the intended behaviour. */
static size_t add_hex(char *out, size_t used, const char *lead, unsigned long v)
{
    int written;

    if (used + 64u >= (size_t)RECORD_MAX) {
        return used;
    }
    written = snprintf(out + used, (size_t)RECORD_MAX - used, "%s%lx", lead, v);
    return (written < 0) ? used : used + (size_t)written;
}

static size_t add_sep(char *out, size_t used)
{
    if (used + 4u >= (size_t)RECORD_MAX) {
        return used;
    }
    out[used] = ' ';
    out[used + 1u] = '|';
    out[used + 2u] = '\0';
    return used + 2u;
}

static size_t add_run(char *out, size_t used, unsigned long v, unsigned long n)
{
    int written;

    if (used + 64u >= (size_t)RECORD_MAX) {
        return used;
    }
    written = snprintf(out + used, (size_t)RECORD_MAX - used, " %lx*%lx", v, n);
    return (written < 0) ? used : used + (size_t)written;
}

static void format_clock_record(const am_machine_t *m, char *out)
{
    const am_chipset_t *c = &m->chipset;
    size_t used = 0u;
    unsigned n;

    used = add_hex(out, used, "", (unsigned long)m->timing.cck);
    used = add_hex(out, used, " ", (unsigned long)c->clxdat);
    used = add_hex(out, used, " ", (unsigned long)c->den_hold);
    used = add_hex(out, used, " ", (unsigned long)c->den_units);
    used = add_hex(out, used, " ", (unsigned long)c->den_out);
    used = add_hex(out, used, " ", (unsigned long)c->den_sr_left);
    for (n = 0u; n < 8u; n++) {
        used = add_hex(out, used, " ", (unsigned long)c->spr_out[n]);
    }
    for (n = 0u; n < 8u; n++) {
        used = add_hex(out, used, " ", (unsigned long)c->spr_sr_left[n]);
    }
    out[used] = '\0';
}

static size_t rle16(char *out, size_t used, const uint16_t *v, unsigned count)
{
    unsigned i = 0u;

    while (i < count) {
        unsigned j = i + 1u;

        while (j < count && v[j] == v[i]) {
            j++;
        }
        used = add_run(out, used, (unsigned long)v[i], (unsigned long)(j - i));
        i = j;
    }
    return used;
}

static size_t rle8(char *out, size_t used, const uint8_t *v, unsigned count)
{
    unsigned i = 0u;

    while (i < count) {
        unsigned j = i + 1u;

        while (j < count && v[j] == v[i]) {
            j++;
        }
        used = add_run(out, used, (unsigned long)v[i], (unsigned long)(j - i));
        i = j;
    }
    return used;
}

static void format_line_record(const am_machine_t *m, char *out)
{
    am_display_line_t l;
    size_t used = 0u;

    memset(&l, 0, sizeof(l));
    if (am_chipset_display_line(&m->chipset, &l) != AM_OK) {
        (void)snprintf(out, RECORD_MAX, "L %llx accessor-refused",
                       (unsigned long long)m->timing.cck);
        return;
    }
    used = add_hex(out, used, "L ", (unsigned long)m->timing.cck);
    used = add_hex(out, used, " ", (unsigned long)l.vpos);
    used = add_hex(out, used, " ", (unsigned long)l.units);
    used = add_sep(out, used);
    used = rle16(out, used, l.colour, l.units);
    used = add_sep(out, used);
    used = rle8(out, used, l.code, l.units);
    used = add_sep(out, used);
    used = rle8(out, used, l.sprites, l.units);
    out[used] = '\0';
}

/* ================================================================== *
 * THE SCENARIOS (ADR-0042 D4).
 *
 * Each is a deterministic script on a freshly composed machine.
 * `setup` runs once, before the first recorded colour clock; `script`
 * runs BEFORE the am_bus_elapse of the colour clock it names and writes
 * through am_chipset_custom_write, which costs no machine time - the
 * only idiom under which a register can be written at an exactly known
 * colour clock (R0413's chip_write, the three Denise suites' own). The
 * record is taken AFTER the elapse.
 *
 * Two DRIVERS, because the listings need one the register scenarios do
 * not have:
 *
 *   MODE_REGISTER - one am_bus_elapse per colour clock, `length`
 *       colour clocks; a record per clock, or per line when
 *       `per_line`.
 *   MODE_PROGRAM  - am_machine_step, the 68000 running the listing,
 *       and a record taken once per SCAN LINE, at the first step
 *       boundary after the line advanced. `length` counts LINES.
 *       One 68000 instruction is the finest granularity am_machine_step
 *       exposes and machine time may not be advanced by any other means
 *       while a program runs, so a per-clock record is not available
 *       here; the per-line record is, and it is the one that carries
 *       the picture.
 *
 * Length bound (D4): two PAL frames, 141,648 colour clocks. Every
 * scenario below is inside it; the 100-frame idle run is sampled once
 * per line, as D4 requires.
 * ================================================================== */
typedef void (*setup_fn)(am_machine_t *m);
typedef int (*script_fn)(am_machine_t *m, uint32_t k);

#define MODE_REGISTER 0
#define MODE_PROGRAM  1

typedef struct {
    const char *stem;
    const char *title;
    setup_fn setup;
    script_fn script;
    uint32_t length;        /* colour clocks, or LINES in MODE_PROGRAM */
    int per_line;           /* 1: record only on hpos == 0             */
    int mode;
} scenario_t;

/* --- the tiling pattern the latch-driven scenarios paint ----------- */
#define TILE_FIRST_H 40u
#define TILE_STEP    8u
#define TILE_RUNS    20u

static int tile_latches(am_machine_t *m, const uint16_t w[6])
{
    uint16_t h = m->timing.hpos;

    if (h >= TILE_FIRST_H && h < TILE_FIRST_H + TILE_STEP * TILE_RUNS
            && ((unsigned)(h - TILE_FIRST_H) % TILE_STEP) == 0u) {
        load_latches(m, w);
        return 1;
    }
    return 0;
}

/* --- 1: pfprobe - R0427's latch-driven playfield ------------------- */
static void setup_pfprobe(am_machine_t *m)
{
    stage(m, BPU(3));
}

static int script_pfprobe(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];

    (void)k;
    w[0] = 0xF0F0u; w[1] = 0xCCCCu; w[2] = 0xAAAAu;
    w[3] = 0x0000u; w[4] = 0x0000u; w[5] = 0x0000u;
    return tile_latches(m, w);
}

/* --- 2: pfdual - R0427 group 3's dual playfield -------------------- */
static void setup_pfdual(am_machine_t *m)
{
    stage(m, (uint16_t)(BPU(4) | BPLCON0_DBLPF));
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_OF(1, 4, 4));
}

static int script_pfdual(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];

    (void)k;
    /* planes 1 and 3 are playfield 1's, planes 2 and 4 playfield 2's */
    w[0] = 0xFF00u; w[1] = 0x0FF0u; w[2] = 0x00FFu; w[3] = 0xF00Fu;
    w[4] = 0x0000u; w[5] = 0x0000u;
    return tile_latches(m, w);
}

/* --- 3: pfham - R0427 group 4's hold-and-modify -------------------- */
static void setup_pfham(am_machine_t *m)
{
    stage(m, (uint16_t)(BPU(6) | BPLCON0_HOMOD));
}

static int script_pfham(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];

    (void)k;
    /* planes 5 and 6 are HAM's control bits: all four cases appear */
    w[0] = 0xAAAAu; w[1] = 0xCCCCu; w[2] = 0xF0F0u; w[3] = 0xFF00u;
    w[4] = 0x3C3Cu; w[5] = 0x0FF0u;
    return tile_latches(m, w);
}

/* --- 4: pfscroll - R0427 group 6's BPLCON1 scroll ------------------ */
static void setup_pfscroll(am_machine_t *m)
{
    stage(m, BPU(2));
    /* PF1H = 5, PF2H = 3: the odd and even planes delayed differently
     * (F-DN3), so the tap runs at 6 + 2*d for two different d. */
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON1, 0x0035u);
}

static int script_pfscroll(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];

    (void)k;
    w[0] = 0x8001u; w[1] = 0x4002u; w[2] = 0x0000u;
    w[3] = 0x0000u; w[4] = 0x0000u; w[5] = 0x0000u;
    return tile_latches(m, w);
}

/* --- 5: sprmerge - R0428's merge over a playfield ------------------ */
static void setup_sprmerge(am_machine_t *m)
{
    stage(m, BPU(2));
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2, BPLCON2_OF(0, 4, 4));
}

static int script_sprmerge(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];
    int wrote;

    (void)k;
    w[0] = 0x0F0Fu; w[1] = 0x3333u; w[2] = 0x0000u;
    w[3] = 0x0000u; w[4] = 0x0000u; w[5] = 0x0000u;
    wrote = tile_latches(m, w);
    if (m->timing.hpos == 20u) {
        /* pair 0 ATTACHED (node00C6: ATT is the ODD channel's bit),
         * pair 1 unattached, at two positions inside the tiling */
        arm_sprite(m, 0u, 120u, 0, 0xFF00u, 0x0F0Fu);
        arm_sprite(m, 1u, 120u, 1, 0x00FFu, 0xF0F0u);
        arm_sprite(m, 2u, 200u, 0, 0xAAAAu, 0x0000u);
        arm_sprite(m, 5u, 260u, 0, 0x0000u, 0xCCCCu);
        wrote = 1;
    }
    return wrote;
}

/* --- 6: sprpri - R0428 group 3's priority placements --------------- */
static void setup_sprpri(am_machine_t *m)
{
    stage(m, BPU(2));
}

static int script_sprpri(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];
    int wrote;

    w[0] = 0xFFFFu; w[1] = 0x00FFu; w[2] = 0x0000u;
    w[3] = 0x0000u; w[4] = 0x0000u; w[5] = 0x0000u;
    wrote = tile_latches(m, w);
    if (m->timing.hpos == 10u) {
        /* one placement per line, the five Table 7-2 rows and PF2PRI */
        unsigned line = (unsigned)(k / LINE_CCK);

        chip_write(m, AM_CHIPSET_CUSTOM_BPLCON2,
                   BPLCON2_OF(line & 1u, line % 5u, (line + 2u) % 5u));
        arm_sprite(m, 0u, 130u, 0, 0xFFFFu, 0x0000u);
        arm_sprite(m, 3u, 130u, 0, 0x0000u, 0xFFFFu);
        wrote = 1;
    }
    return wrote;
}

/* --- 7: clxsweep - R0429's collision driver ------------------------ */
static void setup_clxsweep(am_machine_t *m)
{
    stage(m, BPU(4));
}

static int script_clxsweep(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];
    int wrote;

    w[0] = 0xFF00u; w[1] = 0x0FF0u; w[2] = 0x00FFu; w[3] = 0xF00Fu;
    w[4] = 0x0000u; w[5] = 0x0000u;
    wrote = tile_latches(m, w);
    if (m->timing.hpos == 5u) {
        unsigned line = (unsigned)(k / LINE_CCK);
        uint16_t clxcon = (uint16_t)((CLX_ENBP(1) | CLX_ENBP(2)) << (line & 1u));

        clxcon = (uint16_t)(clxcon | CLX_MVBP(1) * (line & 1u)
                            | CLX_ENSP(0) | CLX_ENSP(1));
        chip_write(m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
        arm_sprite(m, 0u, 140u, 0, 0xFFFFu, 0x0000u);
        arm_sprite(m, 2u, 150u, 0, 0xFFFFu, 0xFFFFu);
        wrote = 1;
    }
    if (m->timing.hpos == 200u) {
        (void)chip_clx(m);      /* a CPU read, mid-line: C-CX3 */
        wrote = 1;
    }
    return wrote;
}

/* --- 8 (i): idle100 - a hundred idle PAL frames -------------------- */
static void setup_idle(am_machine_t *m)
{
    (void)compose(m);
    park_the_copper(m);
    (void)drive_to(m, 100u, 0u);
}

/* --- 9 (ii): color00 - COLOR00 mid-line by the CPU and the Copper -- */
static void setup_color00(am_machine_t *m)
{
    (void)compose(m);
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(m, AM_CHIPSET_CUSTOM_COLOR00, 0x0123u);
    /* the Copper's own list: WAIT line 103, colour clock $30, then a
     * MOVE to COLOR00, then a WAIT that never wakes */
    put(m, COPPER_LIST + 0u, (uint16_t)((103u << 8) | 0x0061u));
    put(m, COPPER_LIST + 2u, 0xFFFEu);
    put(m, COPPER_LIST + 4u, OFF_COLOR00);
    put(m, COPPER_LIST + 6u, 0x0456u);
    put(m, COPPER_LIST + 8u, 0xFFFFu);
    put(m, COPPER_LIST + 10u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
    (void)drive_to(m, 100u, 0u);
}

static int script_color00(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 60u) {
        chip_write(m, AM_CHIPSET_CUSTOM_COLOR00, 0x0789u);   /* by the CPU */
        return 1;
    }
    return 0;
}

/* --- 10 (iii): bpuraise - BPU raised after 20 and 200 periods ------ */
static void setup_bpuraise(am_machine_t *m)
{
    stage(m, BPU(0));
}

/*
 * TWO IDLE STRETCHES, one on each of two lines, and the LENGTHS ARE THE
 * POINT (D5 obligation 10's fourth mutation). The six latches are
 * loaded with BPU = 0, so nothing is displayed but the serializers
 * shift and the six histories fill; sixteen lores pixels later the
 * serializers are dry and den_out is 0, and only den_hist keeps the
 * data alive - for 64 more hires periods, the width of the history the
 * delay tap reads. BPU is then raised 20 periods after the drain on the
 * first line (INSIDE the tap's reach: the ungated model shows the
 * word's tail) and 200 periods after it on the second (OUTSIDE it: the
 * histories really are zero and both models show background).
 */
static int script_bpuraise(am_machine_t *m, uint32_t k)
{
    uint16_t w[6];
    uint16_t h = m->timing.hpos;

    (void)k;
    code_word(w, 0x07u);
    if (m->timing.vpos == 101u || m->timing.vpos == 103u) {
        if (h == 40u) {
            load_latches(m, w);
            return 1;
        }
        /* the load spends 16 lores pixels = 32 periods = 8 colour
         * clocks, so the serializer is dry from colour clock 49 */
        if (m->timing.vpos == 101u && h == 54u) {
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(3));  /* +20 periods */
            return 1;
        }
        if (m->timing.vpos == 103u && h == 99u) {
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(3));  /* +200 periods */
            return 1;
        }
        if (h == 150u) {
            load_latches(m, w);         /* the CPU resumes the display */
            return 1;
        }
        if (h == 200u) {
            chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(0));
            return 1;
        }
    }
    return 0;
}

/* --- 11 (iii-b): dmawake - a plane-1 DMA landing wakes the engine -- */
static void setup_dmawake(am_machine_t *m)
{
    unsigned i;

    (void)compose(m);
    park_the_copper(m);
    for (i = 0u; i < 64u; i++) {
        put(m, PLANE_BASE + 2u * i, (uint16_t)(0xF00Fu ^ (uint16_t)(i * 0x1111u)));
    }
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(m, AM_CHIPSET_CUSTOM_COLOR00, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COLOR01, 0x0FFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTH,
               (uint16_t)((PLANE_BASE >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1PTL, (uint16_t)(PLANE_BASE & 0xFFFEu));
    chip_write(m, AM_CHIPSET_CUSTOM_BPL1MOD, (uint16_t)(0x10000u - 40u));
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPU(1));
    (void)drive_to(m, 100u, 0u);
}

/*
 * THE B-1 WITNESS. BPLEN goes on MID-LINE, on a machine whose Denise
 * has been idle since reset; every pixel of the DMA-fed display that
 * follows arrives through bpl_tick's plane-1 landing, which calls
 * den_load directly. With the invalidation in the BPL1DAT register case
 * alone - the ADR's own first draft - this scenario's lines would be
 * blank, and the golden would say so.
 */
static int script_dmawake(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 30u) {
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
        return 1;
    }
    if (m->timing.vpos == 104u && m->timing.hpos == 30u) {
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON, DMACON_BPLEN);
        return 1;
    }
    return 0;
}

/* --- 12 (iv): sprarm - armed mid-line, sixteen bits, then DISARMED - */
static void setup_spridle(am_machine_t *m)
{
    unsigned i;

    (void)compose(m);
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    for (i = 0u; i < 16u; i++) {
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + 16u + i),
                   (uint16_t)(0x0300u + i));
    }
    (void)drive_to(m, 100u, 0u);
}

/*
 * SCENARIO (iv), and the ADR's own correction of its first form: the
 * draft armed a sprite and never disarmed it, so sprite quiescence was
 * never RE-ENTERED and the scenario proved half of what it was for.
 * Here channel 4 is armed mid-line while the playfield is idle, runs
 * its sixteen bits (node00C8's run is unconditional - C-DS10), and is
 * then DISARMED by a SPRxCTL write; the flag comes back at the next
 * line boundary.
 */
static int script_sprarm(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 30u) {
        arm_sprite(m, 4u, 200u, 0, 0xF00Fu, 0x0FF0u);
        return 1;
    }
    if (m->timing.vpos == 101u && m->timing.hpos == 150u) {
        disarm_sprite(m, 4u);      /* "Writing to SPRxCTL disables the sprite" */
        return 1;
    }
    return 0;
}

/*
 * SCENARIO (iv-b), THE B-2 WITNESS AND THE PLACEMENT CONTRACT'S OWN
 * SCENARIO. HSTART 200 is EVEN, so the comparator matches at q = 0 of
 * colour clock 100 and the sixteen shifts run at q = 0 and q = 2 of
 * clocks 100..107. SPRxCTL is written at clock 103, mid-word: the
 * channel is disarmed and the converter finishes anyway. At the
 * inter-tick instant after clock 107 the channel holds spr_sr_left = 0
 * AND a non-zero spr_out - the state the sixteenth shift latches in the
 * same period it zeroes the counter, which attempt 1's B-2 found
 * missing from the predicate - and only at q = 0 of clock 108 is
 * spr_out cleared. From there the predicate is true and the flag is
 * still 0, all the way to the next hpos == 0 tick.
 */
static int script_sprctlmid(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 30u) {
        arm_sprite(m, 6u, 200u, 0, 0xFFFFu, 0x0000u);
        return 1;
    }
    if (m->timing.vpos == 101u && m->timing.hpos == 103u) {
        disarm_sprite(m, 6u);
        return 1;
    }
    return 0;
}

/*
 * SCENARIO (iv-b'), ADDED AT GATE 3 AND NOT IN ADR-0042 D4's LIST, WITH
 * THE REASON STATED RATHER THAN THE SCENARIO SLIPPED IN.
 *
 * D5 obligation 10 predicts that dropping the spr_out term from the
 * predicate is caught by scenario (iv-b), "a stale spr_out in the
 * golden's per-clock record". IT IS NOT, and Gate 3's first mutation
 * pass found the gap: the sprite flag is re-derived at the END of the
 * hpos == 0 tick, and that tick's own q = 0 has already cleared the
 * spr_out of any converter that finished EARLIER. At the only instant
 * the re-derivation looks, a channel with spr_sr_left == 0 therefore
 * has spr_out == 0 too - unless its SIXTEENTH SHIFT LANDED INSIDE THE
 * BOUNDARY TICK ITSELF. The term is not dead; it is reachable on
 * exactly one class of line, and no scenario in D4's list produces one.
 *
 * This scenario produces two, in the same run and on different lines,
 * from the arithmetic of the shift boundary (q = 0 and q = 2 of every
 * colour clock, sixteen shifts over eight clocks):
 *
 *   HSTART 438 -> the match is at q = 0 of colour clock 219, and the
 *   SIXTEENTH shift is at q = 2 of clock 226, the LAST clock of the
 *   line. At the TOP of the next hpos == 0 tick spr_out is still
 *   non-zero and the predicate is false; at its END, q = 0 has cleared
 *   it and the predicate is true. A re-derivation placed at the top
 *   therefore misses the instant and the flag stays 0 for another whole
 *   line - obligation 2's liveness instant, and the D5 mutation "the
 *   sprite re-derivation placed at the TOP of the hpos == 0 tick".
 *
 *   HSTART 440 -> the match is at q = 0 of clock 220, and the sixteenth
 *   shift is at q = 2 of the NEXT LINE'S clock 0 - inside the boundary
 *   tick. At the END of that tick spr_sr_left is 0 and spr_out is NOT,
 *   so the predicate is false and the flag must stay 0; dropping the
 *   spr_out term sets it, the next clock's den_sprites is skipped, and
 *   the gated model carries a stale spr_out the ungated model clears -
 *   visible in the per-clock record and caught by safety at the same
 *   instant.
 *
 * Both channels are DISARMED mid-word, so the runs finish (C-DS10) and
 * quiescence is re-entered. Nothing here is a new claim about the
 * hardware: it is the same node00C8 sixteen-bit run the other sprite
 * scenarios use, placed where the line boundary cuts it.
 */
static int script_sprwrap(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 30u) {
        arm_sprite(m, 3u, 438u, 0, 0xFFFFu, 0x0000u);
        return 1;
    }
    if (m->timing.vpos == 101u && m->timing.hpos == 222u) {
        disarm_sprite(m, 3u);
        return 1;
    }
    if (m->timing.vpos == 103u && m->timing.hpos == 30u) {
        arm_sprite(m, 5u, 440u, 0, 0x0000u, 0xFFFFu);
        return 1;
    }
    if (m->timing.vpos == 103u && m->timing.hpos == 223u) {
        disarm_sprite(m, 5u);
        return 1;
    }
    return 0;
}

/* --- 14 (v): clxidle - CLXCON and CLXDAT at every clock of a line -- */
static int script_clxidle(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u) {
        uint16_t h = m->timing.hpos;

        /* the whole CLXCON space the closed form reads, walked: the six
         * ENBP bits against the six MVBP bits, one pairing per clock */
        chip_write(m, AM_CHIPSET_CUSTOM_CLXCON,
                   (uint16_t)(((unsigned)h & 0x3Fu)
                              | (((unsigned)h >> 6) & 0x3Fu) << 6));
        (void)chip_clx(m);
        return 1;
    }
    return 0;
}

/* --- 15 (vi): window - closed and reopened mid-line ---------------- */
static int script_window(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 101u && m->timing.hpos == 40u) {
        /* HSTART 255, HSTOP 256: one lores position wide, i.e. shut for
         * all practical purposes - the border is COLOR00 either way
         * (F-DN4), and what changes is where den_collide may fire */
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2CFFu);
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2C00u);
        return 1;
    }
    if (m->timing.vpos == 101u && m->timing.hpos == 140u) {
        /* R0580 (RE-10.2): the golden script's input is KEPT ($0000, as frozen); under ADR-0037 A3 HSTART 0 never matches, so this
         * write no longer reopens the window, and the regenerated denise_state_window golden records that (RULE CHANGED). */
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0000u);
        chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
        return 1;
    }
    return 0;
}

/* --- 16 (vii): rundry - BPLEN off with BPU != 0 after a display ---- */
static int script_rundry(am_machine_t *m, uint32_t k)
{
    (void)k;
    if (m->timing.vpos == 100u && m->timing.hpos == 5u) {
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
        return 1;
    }
    if (m->timing.vpos == 103u && m->timing.hpos == 100u) {
        /* BPLEN off with BPU still 1: C-DN5's run-dry. The serializers
         * finish their sixteen bits and then emit 0; the histories take
         * 64 more hires periods to clear; quiescence follows. */
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON, DMACON_BPLEN);
        return 1;
    }
    return 0;
}

/* --- 17 (viii): ntsclong - an NTSC long line ----------------------- */
static void setup_ntsc(am_machine_t *m)
{
    (void)compose_ntsc(m);
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(m, AM_CHIPSET_CUSTOM_COLOR00, 0x0246u);
    (void)drive_to(m, 100u, 0u);
}

/* --- 18 (viii): pal313 - LACE, and the long PAL field -------------- */
static void setup_pal313(am_machine_t *m)
{
    (void)compose(m);
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    /* LACE, so the field flop alternates and one field of the pair is
     * 313 lines (R0431/ADR-0040 D2) */
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, BPLCON0_LACE);
    (void)drive_to(m, 100u, 0u);
}

/* ================================================================== *
 * THE FOUR LISTINGS, RUN AS PROGRAMS (ADR-0042 D4)
 * ================================================================== *
 *
 * THE STRONGEST ORACLE IN THE RELEASE, for the reason R0427's group 1
 * and R0428's group 1 were: nothing in these programs was authored
 * here. Commodore wrote them, node02CC / node02CD / node02D1 / node02D2
 * / node02D3 print them, and they run on real hardware.
 *
 * THE WORDS BELOW ARE THE SAME ARRAYS test_denise_playfield.c and
 * test_denise_sprites.c already carry, COPIED and not re-derived, and
 * the copy is deliberate: ADR-0042's Constraints forbid touching those
 * files, and a test that #included another test's private data would
 * couple two suites whose independence is itself evidence. How the
 * words were produced is recorded there in full - each listing
 * assembled from the corpus text with m68k-linux-gnu-as, the .text
 * section emitted as an array, the assembler a development aid and not
 * a test dependency, and one substitution (the printed `BRA ....`
 * ellipsis of the lores and HAM listings becomes `RTS`) - and the
 * arrays here are byte-identical to those, which `verify` would notice
 * the moment they were not, because the four scenarios' goldens are the
 * pre-change engine's own output on these exact words.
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
/* Loads a listing at PROGRAM_BASE and boots the machine into it through
 * the reset vectors - R0426's own loader, unchanged in shape. */
static int load_listing(am_machine_t *m, const uint16_t *words, unsigned count)
{
    unsigned char vector_image[8];
    unsigned i;

    if (!compose(m)) {
        return 0;
    }
    vector_image[0] = (unsigned char)(INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(PROGRAM_BASE & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK) {
        return 0;
    }
    if (am_machine_reset(m) != AM_OK) {
        return 0;
    }
    if (am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        return 0;
    }
    for (i = 0u; i < count; i++) {
        put(m, PROGRAM_BASE + 2u * (uint32_t)i, words[i]);
    }
    m->cpu.pc = PROGRAM_BASE;
    m->cpu.ssp -= 4u;
    (void)am_memory_storage_write32(&m->memory, m->cpu.ssp, HALT_ADDR);
    return 1;
}

static void run_listing(am_machine_t *m, unsigned limit)
{
    unsigned steps = 0u;

    while (m->cpu.pc != HALT_ADDR && steps < limit) {
        if (am_machine_step(m) != AM_OK) {
            break;
        }
        steps++;
    }
}

/*
 * ONE UNIT OF PROGRESS FOR A LISTING SCENARIO, and WHICH UNIT IT IS
 * DEPENDS ON WHETHER THE PROGRAM IS STILL RUNNING.
 *
 * Two of the four listings RETURN - the lores and HAM ones end with the
 * RTS this project substitutes for their printed `BRA ....` ellipsis,
 * and node02D2's sprite_display.asm ends with a real one - and from
 * that moment the display is driven by the COPPER LIST and the DMA
 * channels they left running, not by the 68000. Stepping the CPU past
 * the harness's sentinel would execute whatever chip RAM holds at
 * HALT_ADDR, which is the three Denise suites' own reason for switching
 * to the bus at exactly this point (their run_to_completed_line does
 * not step the CPU either). The hires listing never returns and must be
 * stepped, or its own VLOOP stops servicing VERTB and the bitplane
 * pointer is never reloaded.
 */
static int advance_one(am_machine_t *m)
{
    if (m->cpu.pc == HALT_ADDR) {
        return elapse1(m);
    }
    return am_machine_step(m) == AM_OK;
}

static void step_to_line(am_machine_t *m, uint16_t vpos, unsigned limit)
{
    unsigned steps = 0u;

    while (steps < limit && m->timing.vpos != vpos) {
        if (!advance_one(m)) {
            return;
        }
        steps++;
    }
}

static void step_frames(am_machine_t *m, uint32_t frames, unsigned limit)
{
    uint32_t target = m->timing.frame + frames;
    unsigned steps = 0u;

    while (steps < limit && m->timing.frame < target) {
        if (!advance_one(m)) {
            return;
        }
        steps++;
    }
}

/* --- 19: lores - node02CC lores_playfield.asm ---------------------- */
static void setup_lores(am_machine_t *m)
{
    (void)load_listing(m, k_lores, 68u);
    run_listing(m, 500000u);           /* it returns: the Copper drives on */
    step_to_line(m, 90u, 2000000u);
}

/* --- 20/21: hires - node02CD hires_playfield.asm, BOTH LOF ARMS ---- *
 *
 * The listing sets LACE in its very first BPLCON0 write ($9204), so the
 * field flop alternates and its own `MOVE.W 4(A0),D0 / BPL` arm test
 * takes a different branch on each field (R0431/ADR-0040 D4: VPOSR's
 * LOF bit reads the flop). One scenario per arm, selected by the
 * PARITY of the field the recording starts in, so a failure names the
 * arm rather than "the hires listing".
 */
static void setup_hires_arm(am_machine_t *m, unsigned parity)
{
    unsigned guard = 0u;

    (void)load_listing(m, k_hires, 103u);
    while (m->chipset.dmacon == 0u && guard < 2000000u) {
        if (am_machine_step(m) != AM_OK) {
            return;
        }
        guard++;
    }
    step_frames(m, 2u, 4000000u);
    while ((unsigned)m->timing.lof != parity && guard < 4000000u) {
        step_frames(m, 1u, 4000000u);
        guard += 1000u;
    }
    step_to_line(m, 40u, 4000000u);
}

static void setup_hires0(am_machine_t *m)
{
    setup_hires_arm(m, 0u);
}

static void setup_hires1(am_machine_t *m)
{
    setup_hires_arm(m, 1u);
}

/* --- 22: ham - node02D1 HAM_playfield.asm -------------------------- */
static void setup_ham(am_machine_t *m)
{
    (void)load_listing(m, k_ham, 123u);
    run_listing(m, 500000u);
    step_to_line(m, 90u, 2000000u);
}

/* --- 23: sprmove - node02D3's limits on node02D2's structure ------- */
static void setup_sprmove(am_machine_t *m)
{
    (void)load_listing(m, k_spr_display, 141u);
    run_listing(m, 500000u);
    step_to_line(m, 300u, 2000000u);
    /* sprite_move.asm's LEFTMOST position: POS byte 64, VSTART 44,
     * VSTOP 50, written as single BYTES into the sprite structure the
     * running Copper list already points at - the program's own access
     * shape (node02D3). */
    put_byte(m, SHIP_STRUCT + 0u, 44u);
    put_byte(m, SHIP_STRUCT + 1u, 64u);
    put_byte(m, SHIP_STRUCT + 2u, 50u);
    step_to_line(m, 40u, 2000000u);
}

/*
 * AND THE RIGHTMOST LIMIT, written in the NEXT vertical blank rather
 * than mid-field, because that is when the program itself writes it and
 * when the sprite DMA can act on it: the channel fetches its control
 * words once per field, before VSTART, so a POS byte written after the
 * ship has already been drawn cannot move it until the following field.
 * POS byte 215 gives HSTART 430, three lores positions short of the
 * window's right edge - which is what "bounced around on the screen,
 * changing direction whenever it reaches an edge" means, and what the
 * scenario runs long enough to show.
 */
static int script_sprmove(am_machine_t *m, uint32_t k)
{
    if (k == 260u) {
        put_byte(m, SHIP_STRUCT + 1u, 215u);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
static const scenario_t k_scenarios[] = {
    { "pfprobe",   "R0427's latch-driven playfield, BPU 3, twenty tiled words a line",
      setup_pfprobe,   script_pfprobe,   6u * LINE_CCK, 0, MODE_REGISTER },
    { "pfdual",    "R0427 group 3 - dual playfield, PF2PRI and the two codes",
      setup_pfdual,    script_pfdual,    6u * LINE_CCK, 0, MODE_REGISTER },
    { "pfham",     "R0427 group 4 - hold-and-modify, all four control cases",
      setup_pfham,     script_pfham,     6u * LINE_CCK, 0, MODE_REGISTER },
    { "pfscroll",  "R0427 group 6 - BPLCON1 scroll, PF1H 5 and PF2H 3",
      setup_pfscroll,  script_pfscroll,  6u * LINE_CCK, 0, MODE_REGISTER },
    { "sprmerge",  "R0428 - four sprites over a playfield, pair 0 ATTACHED",
      setup_sprmerge,  script_sprmerge,  6u * LINE_CCK, 0, MODE_REGISTER },
    { "sprpri",    "R0428 group 3 - Table 7-2's placements, one per line",
      setup_sprpri,    script_sprpri,   10u * LINE_CCK, 0, MODE_REGISTER },
    { "clxsweep",  "R0429 - planes and sprites present, CLXCON swept, CLXDAT read",
      setup_clxsweep,  script_clxsweep, 10u * LINE_CCK, 0, MODE_REGISTER },
    { "idle100",   "(i) a hundred idle PAL frames, sampled once per line",
      setup_idle,      NULL,
      100u * FRAME_LINES * LINE_CCK, 1, MODE_REGISTER },
    { "color00",   "(ii) COLOR00 written mid-line while idle, by the CPU and by the Copper",
      setup_color00,   script_color00,   6u * LINE_CCK, 0, MODE_REGISTER },
    { "bpuraise",  "(iii) BPU raised mid-line 20 and 200 periods after the drain, then BPL1DAT",
      setup_bpuraise,  script_bpuraise,  6u * LINE_CCK, 0, MODE_REGISTER },
    { "dmawake",   "(iii-b) a plane-1 DMA landing waking an idle engine mid-line",
      setup_dmawake,   script_dmawake,   8u * LINE_CCK, 0, MODE_REGISTER },
    { "sprarm",    "(iv) a sprite armed mid-line, its sixteen bits, then DISARMED by SPRxCTL",
      setup_spridle,   script_sprarm,    6u * LINE_CCK, 0, MODE_REGISTER },
    { "sprctlmid", "(iv-b) SPRxCTL mid-word at an even lores start, to the sixteenth shift",
      setup_spridle,   script_sprctlmid, 6u * LINE_CCK, 0, MODE_REGISTER },
    { "sprwrap",   "(iv-b') sixteenth shifts landing ON and INSIDE the hpos == 0 tick",
      setup_spridle,   script_sprwrap,   8u * LINE_CCK, 0, MODE_REGISTER },
    { "clxidle",   "(v) CLXCON changed and CLXDAT read at EVERY colour clock of one line",
      setup_idle,      script_clxidle,   4u * LINE_CCK, 0, MODE_REGISTER },
    { "window",    "(vi) the display window closed and reopened mid-line",
      setup_idle,      script_window,    4u * LINE_CCK, 0, MODE_REGISTER },
    { "rundry",    "(vii) BPLEN off with BPU != 0 after a display - C-DN5's run-dry",
      setup_dmawake,   script_rundry,    8u * LINE_CCK, 0, MODE_REGISTER },
    { "ntsclong",  "(viii) NTSC, the 227/228 alternation across six lines",
      setup_ntsc,      NULL,             6u * 228u,     0, MODE_REGISTER },
    { "pal313",    "(viii) LACE on PAL - the 313-line long field, sampled per line",
      setup_pal313,    NULL,
      3u * (FRAME_LINES + 1u) * LINE_CCK, 1, MODE_REGISTER },
    { "lores",     "node02CC lores_playfield.asm, run as a program",
      setup_lores,     NULL,             24u,           0, MODE_PROGRAM },
    { "hires0",    "node02CD hires_playfield.asm - the LOF = 0 arm",
      setup_hires0,    NULL,             12u,           0, MODE_PROGRAM },
    { "hires1",    "node02CD hires_playfield.asm - the LOF = 1 arm",
      setup_hires1,    NULL,             12u,           0, MODE_PROGRAM },
    { "ham",       "node02D1 HAM_playfield.asm, run as a program",
      setup_ham,       NULL,             24u,           0, MODE_PROGRAM },
    { "sprmove",   "node02D3's own limits on node02D2's sprite_display.asm",
      setup_sprmove,   script_sprmove,  330u,           0, MODE_PROGRAM }
};

#define SCENARIO_COUNT (sizeof(k_scenarios) / sizeof(k_scenarios[0]))

/* ------------------------------------------------------------------ *
 * THE RUNNER
 *
 * One pass over one scenario. `out` non-NULL: write the golden.
 * `golden` non-NULL: compare, line by line, and report the FIRST
 * difference by record index with both records printed - a golden that
 * only says "differs" would be an oracle nobody can use.
 *
 * The same pass carries the invariant checks, so that safety is
 * asserted at exactly the instants the golden records and at every one
 * of them.
 *
 * WHY LIVENESS IS CHECKED WHERE IT IS, and this is the design's own
 * shape rather than a convenience:
 *
 *   den_pf_quiet - at EVERY sampled instant, in both modes. Every
 *      write that clears it (den_load, from either of its two callers)
 *      also makes its predicate FALSE in the same statement, and the
 *      re-derivation runs at the END of the tick, after cop_tick's and
 *      bpl_tick's own writes for that colour clock. There is therefore
 *      no instant at which the predicate can be true and the flag 0.
 *
 *   den_spr_quiet - only at instants that FOLLOW an hpos == 0 tick,
 *      i.e. only in MODE_REGISTER, where the sampling instant is known
 *      exactly. That is the whole of D1's second half: between
 *      quiescence reached mid-line and the next line boundary the
 *      predicate is true and the flag is 0, deliberately, and a check
 *      that asserted otherwise would be asserting a promise the design
 *      does not make. In MODE_PROGRAM no sample lands on hpos == 0 -
 *      am_machine_step's granularity is an instruction - so the check
 *      is SKIPPED there and the count of instants it saw is reported,
 *      rather than being silently vacuous.
 * ------------------------------------------------------------------ */
typedef struct {
    uint32_t records;
    int golden_ok;
    uint32_t first_diff;            /* record index, or 0xFFFFFFFF */
    int safe_pf_ok;
    int safe_spr_ok;
    int live_pf_ok;
    int live_spr_ok;
    uint64_t bad_cck;
    uint32_t live_spr_instants;
    uint32_t lines;
} pass_result_t;

static char g_want[RECORD_MAX];
static char g_got[RECORD_MAX];

static void trim_newline(char *s)
{
    size_t n = strlen(s);

    while (n > 0u && (s[n - 1u] == '\n' || s[n - 1u] == '\r')) {
        s[--n] = '\0';
    }
}

static void emit(pass_result_t *r, FILE *out, FILE *golden, const char *record)
{
    if (out != NULL) {
        (void)fprintf(out, "%s\n", record);
    }
    if (golden != NULL && r->golden_ok) {
        if (fgets(g_golden_line, (int)sizeof(g_golden_line), golden) == NULL) {
            r->golden_ok = 0;
            r->first_diff = r->records;
            (void)snprintf(g_want, sizeof(g_want), "<end of golden>");
            (void)snprintf(g_got, sizeof(g_got), "%s", record);
        } else {
            trim_newline(g_golden_line);
            if (strcmp(g_golden_line, record) != 0) {
                r->golden_ok = 0;
                r->first_diff = r->records;
                (void)snprintf(g_want, sizeof(g_want), "%s", g_golden_line);
                (void)snprintf(g_got, sizeof(g_got), "%s", record);
            }
        }
    }
    r->records++;
}

static void sample(const scenario_t *sc, pass_result_t *r, FILE *out, FILE *golden,
                   int at_line_boundary)
{
    /*
     * R0446 (ADR-0054 D4) - ONE SYNC AT THE HEAD, and it covers this
     * whole function: the four predicate reads just below (the
     * safety/liveness invariants), the thirteen reads through `c` in
     * format_clock_record, and therefore every record this suite writes
     * or checks. EVERY scenario passes through here - the nineteen
     * MODE_REGISTER ones and the five MODE_PROGRAM ones alike, whose
     * sample() emits the per-clock record too, at instruction
     * granularity - so this one line is what lets the twenty-four
     * per-clock goldens stand unregenerated.
     */
    const am_chipset_t *c = synced(&g_m);
    int pf = pf_quiet(c);
    int spr = spr_quiet(c);
    int opf = oracle_pf_quiet(c);
    int ospr = oracle_spr_quiet(c);

    if (pf && !opf) {
        if (r->safe_pf_ok) {
            r->bad_cck = g_m.timing.cck;
        }
        r->safe_pf_ok = 0;
    }
    if (spr && !ospr) {
        if (r->safe_spr_ok) {
            r->bad_cck = g_m.timing.cck;
        }
        r->safe_spr_ok = 0;
    }
    if (opf && !pf) {
        if (r->live_pf_ok) {
            r->bad_cck = g_m.timing.cck;
        }
        r->live_pf_ok = 0;
    }
    if (at_line_boundary) {
        r->live_spr_instants++;
        if (ospr && !spr) {
            if (r->live_spr_ok) {
                r->bad_cck = g_m.timing.cck;
            }
            r->live_spr_ok = 0;
        }
    }
    if (at_line_boundary) {
        format_line_record(&g_m, g_record);
        emit(r, out, golden, g_record);
        r->lines++;
    }
    format_clock_record(&g_m, g_record);
    emit(r, out, golden, g_record);
    (void)sc;
}

/* A golden with records left over is as wrong as one that differs: the
 * replay stopped early, and saying so by index is what makes the
 * failure readable. */
static void finish_golden(FILE *golden, pass_result_t *r)
{
    if (golden == NULL || !r->golden_ok) {
        return;
    }
    if (fgets(g_golden_line, (int)sizeof(g_golden_line), golden) != NULL) {
        r->golden_ok = 0;
        r->first_diff = r->records;
        (void)snprintf(g_want, sizeof(g_want), "%s", g_golden_line);
        (void)snprintf(g_got, sizeof(g_got), "<end of replay>");
    }
}

static void run_scenario(const scenario_t *sc, FILE *out, FILE *golden,
                         pass_result_t *r)
{
    uint32_t k;

    memset(r, 0, sizeof(*r));
    r->golden_ok = 1;
    r->safe_pf_ok = 1;
    r->safe_spr_ok = 1;
    r->live_pf_ok = 1;
    r->live_spr_ok = 1;
    r->first_diff = 0xFFFFFFFFu;

    sc->setup(&g_m);

    if (out != NULL) {
        (void)fprintf(out, "# denise_state_%s - %s\n", sc->stem, sc->title);
        (void)fprintf(out, "# ADR-0042 D4: per clock, cck clxdat den_hold den_units "
                           "den_out den_sr_left spr_out[8] spr_sr_left[8]; per line, "
                           "L cck den_done_vpos den_done_units | colour | code | "
                           "sprites, each run-length encoded value*count\n");
    }
    if (golden != NULL) {
        int header;

        for (header = 0; header < 2; header++) {
            if (fgets(g_golden_line, (int)sizeof(g_golden_line), golden) == NULL) {
                r->golden_ok = 0;
                return;
            }
        }
    }

    if (sc->mode == MODE_PROGRAM) {
        uint16_t last = g_m.timing.vpos;
        unsigned steps = 0u;

        for (k = 0u; k < sc->length; k++) {
            while (steps < 8000000u && g_m.timing.vpos == last) {
                if (!advance_one(&g_m)) {
                    r->golden_ok = 0;
                    return;
                }
                steps++;
            }
            last = g_m.timing.vpos;
            sample(sc, r, out, golden, 1);
            if (sc->script != NULL) {
                (void)sc->script(&g_m, k);
            }
        }
        finish_golden(golden, r);
        return;
    }

    for (k = 0u; k < sc->length; k++) {
        if (sc->script != NULL) {
            (void)sc->script(&g_m, k);
        }
        if (!elapse1(&g_m)) {
            r->golden_ok = 0;
            return;
        }
        if (sc->per_line && g_m.timing.hpos != 0u) {
            continue;
        }
        sample(sc, r, out, golden, g_m.timing.hpos == 0u);
    }
    finish_golden(golden, r);
}

/* ------------------------------------------------------------------ */
static void golden_path(char *buf, size_t n, const char *dir, const char *stem)
{
    (void)snprintf(buf, n, "%s/denise_state_%s.golden", dir, stem);
}

static int generate_all(const char *dir)
{
    size_t i;
    static pass_result_t r;

    for (i = 0u; i < SCENARIO_COUNT; i++) {
        char path[512];
        FILE *out;

        golden_path(path, sizeof(path), dir, k_scenarios[i].stem);
        out = fopen(path, "w");
        if (out == NULL) {
            printf("  [FAIL] cannot open %s for writing\n", path);
            return 1;
        }
        run_scenario(&k_scenarios[i], out, NULL, &r);
        (void)fclose(out);
        printf("  generated %-46s %8u records (%u lines)\n", path,
               (unsigned)r.records, (unsigned)r.lines);
    }
    return 0;
}

#if !defined(AM_R0433_PREGATE)

/* ================================================================== *
 * G1/G2 - THE GOLDENS, and the invariants per flag
 * ================================================================== */
static pass_result_t g_r;

static void test_group1_the_goldens(void)
{
    size_t i;

    printf("test_group1_the_goldens_and_the_invariants\n");

    for (i = 0u; i < SCENARIO_COUNT; i++) {
        char path[512];
        static char label[1024];
        FILE *g;

        golden_path(path, sizeof(path), AM_SOURCE_DIR "/tests/machine/frozen",
                    k_scenarios[i].stem);
        g = fopen(path, "r");
        if (g == NULL) {
            (void)snprintf(label, sizeof(label),
                           "the frozen golden %s opens", path);
            CHECK(0, label);
            continue;
        }
        run_scenario(&k_scenarios[i], NULL, g, &g_r);
        (void)fclose(g);

        (void)snprintf(label, sizeof(label),
                       "*** denise_state_%s reproduces BYTE FOR BYTE the golden the "
                       "PRE-R0433 engine wrote (%s; %u records, %u published lines)",
                       k_scenarios[i].stem, k_scenarios[i].title,
                       (unsigned)g_r.records, (unsigned)g_r.lines);
        CHECK(g_r.golden_ok, label);
        if (!g_r.golden_ok && g_r.first_diff != 0xFFFFFFFFu) {
            printf("         first difference at record %u\n",
                   (unsigned)g_r.first_diff);
            printf("         golden: %.200s\n", g_want);
            printf("         replay: %.200s\n", g_got);
        }

        (void)snprintf(label, sizeof(label),
                       "*** SAFETY holds for BOTH flags at every one of %s's %u "
                       "recorded instants: a flag of 1 implies its predicate, so the "
                       "gate never skipped work that would have changed state",
                       k_scenarios[i].stem, (unsigned)g_r.records);
        CHECK(g_r.safe_pf_ok && g_r.safe_spr_ok, label);
        if (!g_r.safe_pf_ok || !g_r.safe_spr_ok) {
            printf("         first unsound instant: cck %llu (%s)\n",
                   (unsigned long long)g_r.bad_cck,
                   g_r.safe_pf_ok ? "den_spr_quiet" : "den_pf_quiet");
        }

        (void)snprintf(label, sizeof(label),
                       "LIVENESS holds for den_pf_quiet at every one of %s's recorded "
                       "instants: it is re-derived at the END of every tick and is a "
                       "PURE function of current state",
                       k_scenarios[i].stem);
        CHECK(g_r.live_pf_ok, label);

        (void)snprintf(label, sizeof(label),
                       "LIVENESS holds for den_spr_quiet at each of %s's %u instants "
                       "that FOLLOW an hpos == 0 tick - the only instants D1 promises "
                       "it, the flag being a function of the machine's TRAJECTORY",
                       k_scenarios[i].stem, (unsigned)g_r.live_spr_instants);
        CHECK(g_r.live_spr_ok, label);
    }
}

/* ================================================================== *
 * G3 - THE PLACEMENT CONTRACT (obligation 2's own half; the mutation
 *      "the sprite re-derivation at every clock" produces IDENTICAL
 *      pixels and identical goldens, so this is the only instrument
 *      that can see it)
 * ================================================================== */
static void test_group3_placement(void)
{
    unsigned k;
    int stayed_down = 1;
    int witness_seen = 0;
    unsigned witness_cck = 0u;

    printf("test_group3_the_sprite_flag_placement_contract\n");

    setup_spridle(&g_m);
    CHECK(spr_quiet(synced(&g_m)) && oracle_spr_quiet(synced(&g_m)),
          "the sprite half is quiescent on an idle machine: nothing armed, nothing "
          "loaded, nothing held");

    CHECK(drive_to(&g_m, 101u, 30u), "the beam reaches line 101, colour clock 30");
    arm_sprite(&g_m, 6u, 200u, 0, 0xFFFFu, 0x0000u);
    CHECK(!spr_quiet(synced(&g_m)),
          "*** arming channel 6 CLEARS den_spr_quiet at the write site - the SPRx case "
          "is one case for all thirty-two offsets, and sprite DMA delivers through the "
          "same case (spr_deliver -> am_chipset_custom_write), which is why one clear "
          "covers three writers");

    /* to the disarm, mid-word */
    CHECK(drive_to(&g_m, 101u, 103u), "the beam reaches colour clock 103, mid-word");
    CHECK(synced(&g_m)->spr_sr_left[6] > 0u && synced(&g_m)->spr_sr_left[6] < 16u,
          "*** the converter is MID-WORD: HSTART 200 is even, so the comparator "
          "matched at q = 0 of colour clock 100 and the sixteen shifts run at q = 0 "
          "and q = 2 of clocks 100..107");
    disarm_sprite(&g_m, 6u);
    CHECK(synced(&g_m)->spr_armed[6] == 0u && synced(&g_m)->spr_sr_left[6] > 0u,
          "SPRxCTL disarms and the current sixteen bits FINISH anyway (C-DS10, "
          "node00C8's unconditional run)");

    /* the B-2 witness: counter 0, spr_out non-zero, for one period */
    for (k = 0u; k < 12u; k++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (synced(&g_m)->spr_sr_left[6] == 0u && synced(&g_m)->spr_out[6] != 0u) {
            witness_seen = 1;
            witness_cck = (unsigned)g_m.timing.hpos;
            break;
        }
    }
    CHECK(witness_seen,
          "*** THE B-2 WITNESS, at an inter-tick instant of its own: spr_sr_left is 0 "
          "AND spr_out is NON-ZERO. The sixteenth shift latches the last bit pair and "
          "zeroes the counter in the SAME period, and spr_out is cleared only at the "
          "next even q. Without the spr_out term the gated model would carry a stale "
          "code the ungated model clears one period later (attempt 1's B-2)");
    CHECK(witness_seen && !spr_quiet(synced(&g_m)) && !oracle_spr_quiet(synced(&g_m)),
          "...and at that instant the PREDICATE is false and the flag is 0, which is "
          "what the third term buys");
    (void)witness_cck;

    /* from here the predicate is true; the flag must stay 0 to the
     * line's end and come up at the next hpos == 0 tick */
    while (g_m.timing.hpos != 0u) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (g_m.timing.hpos == 0u) {
            break;
        }
        if (oracle_spr_quiet(synced(&g_m)) && spr_quiet(synced(&g_m))) {
            stayed_down = 0;
        }
    }
    CHECK(stayed_down,
          "*** THE PLACEMENT CONTRACT: from the clock the last converter finished to "
          "the line's end the predicate is TRUE and den_spr_quiet is still 0. That is "
          "D1's second half made visible - the flag is a function of the machine's "
          "TRAJECTORY, re-derived at the line boundary and nowhere else - and a "
          "re-derivation moved to every clock would fail HERE and nowhere else, "
          "because it paints identical pixels");
    CHECK(oracle_spr_quiet(synced(&g_m)) && spr_quiet(synced(&g_m)),
          "*** and at the instant after the hpos == 0 tick the flag reads 1: liveness, "
          "late by at most one line, never unsafe. The re-derivation sits at the END "
          "of that tick, so the tick's own q = 0 has already cleared any spr_out the "
          "previous clock's sixteenth shift left (attempt 1's B-2 order)");
}

/* ================================================================== *
 * G4 - RESET AND INIT, DIRECTLY (obligation 3's C-7b)
 * ================================================================== */
static void test_group4_reset(void)
{
    printf("test_group4_reset_and_init\n");

    CHECK(compose(&g_m), "a machine composes");
    CHECK(pf_quiet(synced(&g_m)) && spr_quiet(synced(&g_m)),
          "*** both flags are 1 on a freshly composed machine: am_chipset_init memsets "
          "and then writes every field whose canonical value is not zero, and these "
          "two are two of them. A 0 here would still be SOUND and would converge - "
          "which is exactly why it needs its own assertion rather than the invariant");
    CHECK(oracle_pf_quiet(synced(&g_m)) && oracle_spr_quiet(synced(&g_m)),
          "and the two PREDICATES agree, computed from the serializers, the histories "
          "and the eight converters rather than read out of the flags");

    /* drive the machine dirty in BOTH halves, then reset it DIRECTLY */
    park_the_copper(&g_m);
    CHECK(drive_to(&g_m, 100u, 40u), "the beam reaches a known colour clock");
    {
        uint16_t w[6];

        code_word(w, 0x3Fu);
        load_latches(&g_m, w);
    }
    arm_sprite(&g_m, 1u, 150u, 0, 0xFFFFu, 0xFFFFu);
    CHECK(!pf_quiet(synced(&g_m)) && !spr_quiet(synced(&g_m)),
          "with the six latches loaded and a sprite armed, BOTH flags are 0 - so the "
          "reset check below runs on a dirty machine and not on an already-clean one");
    CHECK(elapse1(&g_m) && !pf_quiet(synced(&g_m)),
          "and one colour clock later the playfield half is still 0: the serializers "
          "are shifting");
    /*
     * am_chipset_reset DIRECTLY, and NOT through am_machine_reset - the
     * distinction is this group's whole point and it is R0432's own
     * test-authoring lesson applied before it could bite here.
     * am_machine_reset ends with am_cpu_reset, whose reset-vector bus
     * cycles cost colour clocks; on each of them den_tick runs and the
     * end-of-tick re-derivation would REPAIR a mutated reset line
     * before any assertion taken afterwards could observe it. Taken
     * here, with no colour clock in between, it cannot.
     */
    CHECK(am_chipset_reset(&g_m.chipset) == AM_OK, "the chipset is reset directly");
    CHECK(pf_quiet(synced(&g_m)) && spr_quiet(synced(&g_m)),
          "*** and am_chipset_reset puts BOTH flags back to 1 with their own explicit "
          "lines, WITH NO COLOUR CLOCK IN BETWEEN. A field left out of reset keeps its "
          "pre-reset value, and one omission is a non-deterministic machine after a "
          "RESET instruction (C-DN6). Safety cannot catch this - a flag of 0 claims "
          "nothing - and neither can any check taken after a tick");

    CHECK(compose(&g_m) && am_machine_reset(&g_m) == AM_OK
              && pf_quiet(synced(&g_m)) && spr_quiet(synced(&g_m)),
          "and after am_machine_reset both flags read 1 as well - here they may have "
          "been re-derived by the reset sequence's own twenty colour clocks rather "
          "than written, and this check says no more than that");
}

/* ================================================================== *
 * G5 - CLXDAT AND THE CLOSED FORM (obligation 4)
 * ================================================================== */
static void test_group5_clxdat(void)
{
    unsigned bad = 0u;
    unsigned k;

    printf("test_group5_clxdat_and_the_closed_form\n");

    CHECK(compose(&g_m) && am_machine_reset(&g_m) == AM_OK,
          "an unprogrammed machine composes and is reset");
    /* [AMENDED IN PLACE BY R0580 (specs/right_edge.txt RE-5.2, RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04). RULE CHANGED: the first
     * assertion said $0001 (the reset window open under the interval rule); under A3 the reset window is closed (HSTART 0 never matches
     * Denise's counter) and CLXDAT reads $0000. FIXTURE: the read-and-clear and re-set checks below need an OPEN window, which the reset
     * window no longer is, so the window is opened wide (HSTART = AM_DEN_PICTURE_END_P, HSTOP 511) and the beam driven past the next
     * line's HSTART match (line 1, clock 10) first; the assertions themselves are unchanged.] */
    CHECK(synced(&g_m)->clxdat == 0x0000u && g_m.chipset.clxcon == 0x0000u,
          "*** CLXDAT READS $0000 IMMEDIATELY AFTER RESET, on a machine whose Denise "
          "is fully quiescent: reset leaves DIWSTRT = DIWSTOP = 0, and HSTART 0 never "
          "matches Denise's counter (2..455; R0580, ADR-0037 A3), so the reset window "
          "is CLOSED and PF1-PF2's continuous bit never sets (was $0001 under the "
          "interval rule, RE-5.2)");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, (uint16_t)AM_DEN_PICTURE_END_P);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00FFu);
    CHECK(drive_to(&g_m, 1u, 10u) && synced(&g_m)->clxdat == CLX_PF1_PF2,
          "with the window opened wide (R0580 fixture) and the beam past its match, PF1-PF2 is continuous (node0025)");
    CHECK(chip_clx(&g_m) == CLX_PF1_PF2 && synced(&g_m)->clxdat == 0x0000u,
          "a CPU read reports the bit and CLEARS the register (C-CX2's read-and-clear)");
    CHECK(elapse1(&g_m) && synced(&g_m)->clxdat == CLX_PF1_PF2,
          "*** and the NEXT colour clock sets it again - C-CX3's granularity, "
          "unchanged by the gate: the OR happens at every in-window period whether the "
          "engine is quiescent or not, so a read between two ticks is followed by "
          "exactly the re-set the ungated model performs");

    /*
     * THE WINDOW IS OPENED WIDE BEFORE THE SWEEP, and the line exists
     * because the sweep was WRONG WITHOUT IT - a test-authoring bug
     * this suite had and its own first run found (Gate 3 notes Sec 5).
     * The RESET window - DIWSTRT = DIWSTOP = 0 - is HSTART 0 and HSTOP
     * 256 in LORES positions, so its four periods are in the window
     * only while 2*hpos < 256, i.e. for colour clocks 0..127 of a
     * 227-clock line. On the other 99 clocks den_collide returns at its
     * in_window test and CLXDAT stays 0 whatever CLXCON says, and a
     * sweep that steps one colour clock per combination walks straight
     * through them. DIWSTOP $00FF is HSTOP 255 + 256 = 511, past the
     * 454 positions a PAL line has (F-DN8), so every period of every
     * clock is inside; the vertical half stays open to line 256 by the
     * V8 = /V7 rule, and 4,096 clocks are eighteen lines.
     */
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2; ADR-0037 A3, RATIFIED 2026-12-04): was DIWSTRT $0000 / DIWSTOP $00FF here; the
     * window is now opened wide above (HSTART = AM_DEN_PICTURE_END_P, HSTOP 511, matched on line 1) and stays open: on every line the
     * gate's clear and the HSTART match fall on the same position, the clear first, and HSTOP 511 never matches. */

    /* the closed form's own operands, walked over the whole CLXCON
     * space that can matter to it - the test computes the expected bit
     * from node0025's rule in its own words */
    for (k = 0u; k < 4096u; k++) {
        uint16_t clxcon = (uint16_t)(((k & 0x3Fu)) | ((k >> 6) << 6));
        uint16_t want;
        unsigned i;
        int cpf1 = 1;
        int cpf2 = 1;

        /* node0026: playfield 1 is the odd planes, playfield 2 the even
         * ones; a playfield is present iff every ENABLED plane of it
         * carries its match value. With no data every plane's bit is 0,
         * so an enabled plane whose MVBP bit is 1 is a mismatch. */
        for (i = 1u; i <= 6u; i++) {
            if ((clxcon & CLX_ENBP(i)) == 0u) {
                continue;
            }
            if ((clxcon & CLX_MVBP(i)) != 0u) {
                if ((i & 1u) != 0u) {
                    cpf1 = 0;
                } else {
                    cpf2 = 0;
                }
            }
        }
        want = (cpf1 && cpf2) ? CLX_PF1_PF2 : 0x0000u;

        chip_write(&g_m, AM_CHIPSET_CUSTOM_CLXCON, clxcon);
        (void)chip_clx(&g_m);
        if (!elapse1(&g_m)) {
            bad++;
            break;
        }
        if (synced(&g_m)->clxdat != want) {
            bad++;
        }
    }
    CHECK(bad == 0u,
          "*** and over ALL 4,096 combinations of CLXCON's six ENBP and six MVBP bits, "
          "with the engine quiescent and the window open, CLXDAT carries exactly "
          "PF1-PF2 iff no enabled plane has its match value set - the rule node0025 "
          "and node0026 state, computed here in the test's own words and matched "
          "against the three-operation closed form. Dropping the MVBP mask, or "
          "replacing the ENBP shift by MVBP's, fails this");
}

/* ================================================================== *
 * G6/G7 - THE TWO RESUME PATHS (obligations 5 and 6)
 * ================================================================== */
static void test_group6_resume(void)
{
    unsigned k;
    int lit = 0;

    printf("test_group6_resume_from_dma_and_from_the_cpu\n");

    /* ---- (iii-b) from DMA ---- */
    setup_dmawake(&g_m);
    CHECK(pf_quiet(synced(&g_m)),
          "the engine is quiescent before BPLEN goes on: nothing has ever been loaded");
    CHECK(drive_to(&g_m, 101u, 30u), "the beam reaches line 101, colour clock 30");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN));
    CHECK(pf_quiet(synced(&g_m)),
          "*** the DMACON write does NOT clear the flag, and it must not: enabling "
          "bitplane DMA changes no serializer, no history and no tap. What ends "
          "quiescence is the LANDING, one clock later, and that is why the "
          "invalidation lives inside den_load rather than at a register case");
    for (k = 0u; k < 300u; k++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (!pf_quiet(synced(&g_m))) {
            lit = 1;
            break;
        }
    }
    /* R0551 / ADR-0037 A1 (D1-A1, D7-A1): the landing QUEUES the word and the serializer loads it 6 + 2*d periods later, so at the
     * clock the flag goes down the witness of the landing is the pending entry, not den_sr_left (still 0 there); re-derived. */
    CHECK(lit && synced(&g_m)->den_dl.n > 0u,
          "*** and the fetch engine's plane-1 landing WAKES IT: den_load's own first "
          "line clears den_pf_quiet, so both of its two callers clear it and a "
          "DMA-fed display is never gated. With the clear at the BPL1DAT register case "
          "alone - the ADR's own first draft - this display would be blank, and "
          "scenario (iii-b)'s golden is the witness (attempt 1's B-1)");
    {
        am_display_line_t l;
        int painted = 0;
        unsigned u;

        while (g_m.timing.vpos == 101u) {
            if (!elapse1(&g_m)) {
                break;
            }
        }
        memset(&l, 0, sizeof(l));
        (void)am_chipset_display_line(&g_m.chipset, &l);
        for (u = 0u; u < l.units; u++) {
            if (l.colour[u] != 0x0000u) {
                painted = 1;
            }
        }
        CHECK(painted && l.vpos == 101u,
              "...and line 101 really carries pixels: the resume is a displayed "
              "picture and not merely a flag going down");
    }

    /* ---- (iii) from the CPU, after a SHORT and a LONG idle stretch -- */
    stage(&g_m, BPU(0));
    CHECK(drive_to(&g_m, 101u, 40u), "the beam reaches line 101, colour clock 40");
    {
        uint16_t w[6];
        int short_ok;
        int long_ok;

        code_word(w, 0x07u);
        load_latches(&g_m, w);
        CHECK(!pf_quiet(synced(&g_m)),
              "a CPU BPL1DAT write clears the flag at den_load, whatever BPU says - "
              "BPU is a DISPLAY decision and the serializers load either way");
        /* R0551 / ADR-0037 A1 (D7-A1), re-derived where it lives: the history is retired, and the state that keeps the data alive
         * while both serializers are dry is now the PENDING WORD - the CPU write at clock 40 is queued, ages through clock 41 and
         * loads at age 6 (period 170, clock 42). One clock after the write the serializers are dry, den_out is 0, and the word is
         * pending: dropping the "no word pending" term would gate here and the word would never load (R0551's T-QUIET pins the same
         * hazard with a delay of 15, M-QUIET). The old instant (clock 54) now reads 1: the word has loaded and shifted out, and with
         * no delay line nothing remains to show. */
        CHECK(drive_to(&g_m, 101u, 41u), "one colour clock passes");
        short_ok = !pf_quiet(synced(&g_m)) && synced(&g_m)->den_sr_left == 0u
                   && synced(&g_m)->den_out == 0u && synced(&g_m)->den_dl.n == 1u;
        CHECK(short_ok,
              "*** one colour clock after the write the flag is STILL 0: den_sr_left "
              "is 0 and den_out is 0, but a word is pending and loads at age 6. "
              "Dropping the pending term would gate here and lose the word a BPU raise "
              "is about to display");
        CHECK(drive_to(&g_m, 101u, 105u), "and sixty-four more colour clocks pass");
        long_ok = pf_quiet(synced(&g_m));
        CHECK(long_ok,
              "*** two hundred hires periods after the drain the flag is 1 again: the "
              "word has loaded and shifted out and nothing is pending (R0551: was 'the "
              "histories are 64 bits wide, every one has shifted out'), and the "
              "end-of-tick re-derivation put the flag back up on the very clock the "
              "predicate became true");
    }
}

/* ================================================================== *
 * G8 - THE SPRITE CASES (obligation 7)
 * ================================================================== */
static void test_group8_sprites(void)
{
    unsigned k;
    int presence_seen = 0;
    int colour_seen = 0;

    printf("test_group8_sprites\n");

    setup_spridle(&g_m);
    CHECK(drive_to(&g_m, 101u, 30u), "the beam reaches line 101, colour clock 30");
    arm_sprite(&g_m, 4u, 200u, 0, 0xF00Fu, 0x0FF0u);
    for (k = 0u; k < LINE_CCK; k++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (g_m.timing.hpos == 0u) {
            break;
        }
    }
    {
        am_display_line_t l;
        unsigned u;

        memset(&l, 0, sizeof(l));
        (void)am_chipset_display_line(&g_m.chipset, &l);
        for (u = 0u; u < l.units; u++) {
            if (l.sprites[u] == 0x10u) {
                presence_seen = 1;
            }
            if (l.colour[u] >= 0x0300u && l.colour[u] <= 0x030Fu) {
                colour_seen = 1;
            }
        }
    }
    CHECK(presence_seen,
          "*** the PRESENCE BUFFER carries channel 4's bit on the line it was armed "
          "on (C-DS4, ADR-0038 D5): den_sprites' skip path writes *out_present before "
          "returning, so a period that skips still records the presence the ungated "
          "loop would have recorded - 0 - and a period that does not skip records the "
          "real thing");
    CHECK(colour_seen,
          "*** and the sprite's own colour reaches the emitted line: the skip returns "
          "`rgb`, the PLAYFIELD colour, and never a stale `sprite_rgb` - which on an "
          "idle line would have painted the local's initial 0 over the background");

    CHECK(spr_quiet(synced(&g_m)) == 0,
          "the flag is still 0 while the channel is armed: an armed converter reloads "
          "at every comparator match, so it never stops on its own (F-DS13)");
    disarm_sprite(&g_m, 4u);
    for (k = 0u; k < 2u * LINE_CCK; k++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (spr_quiet(synced(&g_m))) {
            break;
        }
    }
    CHECK(spr_quiet(synced(&g_m)) && oracle_spr_quiet(synced(&g_m)),
          "*** and after SPRxCTL disarms it the channel finishes its sixteen bits and "
          "sprite quiescence is RE-ENTERED at the next line boundary - the half of "
          "scenario (iv) the ADR's first draft never reached, because it armed a "
          "sprite and never disarmed one");
}
#endif /* !AM_R0433_PREGATE */

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--generate") == 0) {
        printf("=== R0433 Denise-state golden generator (ADR-0042 D4) ===\n");
        printf("    %u scenarios into %s\n\n", (unsigned)SCENARIO_COUNT, argv[2]);
        return generate_all(argv[2]);
    }
    if (argc > 1) {
        printf("usage: %s [--generate <dir>]\n", argv[0]);
        return 2;
    }

#if defined(AM_R0433_PREGATE)
    /*
     * The pre-gate build exists only to write the goldens from the
     * engine as it stood before the gate. It cannot check anything: the
     * two flags it would check do not exist. Refusing is the honest
     * outcome; returning 0 would be a green run that asserted nothing.
     */
    printf("this is the PRE-GATE build (-DAM_R0433_PREGATE): only "
           "--generate <dir> is available\n");
    return 2;
#else
    printf("=== R0433 Denise quiescence gate - the equivalence, at every colour "
           "clock (ADR-0042) ===\n\n");

    test_group1_the_goldens();
    printf("\n");
    test_group3_placement();
    printf("\n");
    test_group4_reset();
    printf("\n");
    test_group5_clxdat();
    printf("\n");
    test_group6_resume();
    printf("\n");
    test_group8_sprites();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
#endif
}
