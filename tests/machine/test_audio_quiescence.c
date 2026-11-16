/*
 * test_audio_quiescence.c
 *
 * Host-Side Automated Validation for R0432 - Real-Time Fidelity
 * Recovery, RTF-3's first release: THE AUDIO QUIESCENCE GATE
 * (ADR-0041, RATIFIED by Francesco 2026-09-04 together with the
 * amendment to ADR-0029 D7). Same tiny, dependency-free [PASS]/[FAIL]
 * style as every other test file here.
 *
 * WHAT IS UNDER TEST, and why this suite does not look like the others.
 * R0432 changes NOTHING a program can observe. Its whole content is an
 * EQUIVALENCE: a channel in state 000, with its DMA off, whose period
 * counter already equals its period register, can have its whole
 * colour clock skipped, because the only thing the ungated model does
 * on that clock is `aud_percnt := aud_per` - an assignment that is a
 * no-op exactly when the third term of that predicate holds. A suite
 * that asserted new behaviour would therefore be asserting the wrong
 * thing. This one tries to FALSIFY the equivalence instead, with three
 * instruments:
 *
 *   1. THE AUDIO-STATE GOLDEN (ADR-0041 D4, the release's specified
 *      artifact). Fifteen deterministic scenarios, one record per
 *      colour clock, sixty-two fields per record: the fourteen
 *      ADR-0029 D1 fields of all four channels, ADKCON, DMACON's
 *      DMAEN+AUDxEN, INTREQ's four audio bits, `dma_slot_taken` and
 *      the IPL the chipset presents. The files under
 *      tests/machine/frozen/ were GENERATED FROM THE UNMODIFIED
 *      ENGINE, in their own commit whose parent is the last commit
 *      before any engine edit, and every later build must reproduce
 *      them BYTE FOR BYTE. That is the whole proof, and it is a proof
 *      the implementation cannot influence: the oracle is a file
 *      written by the code the change replaces.
 *
 *   2. THE INVARIANT, IN ITS TWO PARTS (ADR-0041 D1, Gate 2 attempt 2's
 *      C-2). SOUNDNESS - a set bit implies its definition - is checked
 *      at EVERY colour clock of every scenario, because that is what
 *      the equivalence rests on. COMPLETENESS - the bit EQUALS the
 *      definition - is checked only at the end of a tick on which the
 *      scenario's script wrote nothing, because ADR-0029 D7's
 *      write-ordering contract puts a Copper or CPU write AFTER
 *      aud_tick's point, and because D2's invalidation rules are
 *      deliberately over-approximate: a value-neutral write clears a
 *      bit whose definition is still true, and the next arc puts it
 *      back. Over-approximation is the safe direction. The unsafe one -
 *      a set bit whose definition is false - is what soundness forbids
 *      at every instant.
 *
 *   3. THE NAMED CASES the ADR's obligations 5, 6 and 7 enumerate, and
 *      the reset value asserted DIRECTLY: soundness alone would not
 *      catch a reset that left the mask 0 (nothing would be set, so
 *      nothing could be unsound) - it would only cost the saving, in
 *      silence. That is why obligation 2 asks for the direct check.
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   - ADR-0029 D2's BINDING ARC TABLE, through which the quiescence
 *     predicate is DEFINED here in the test's own words, computed from
 *     public state (aud_state, DMACON, aud_percnt, aud_per) and never
 *     read out of the engine's own mask.
 *   - THE PRE-CHANGE ENGINE ITSELF, frozen into the goldens.
 *   - THE MANUAL'S OWN NUMBERS where a scenario uses them: node02D9's
 *     sinewave listing (LEN 4, VOL 64, PER 447, its four data words),
 *     node00DA's sixteen-word table, node00DD's stated minimum period
 *     124, node00DF's 1 KHz period 447.
 *
 * WHAT THIS SUITE DELIBERATELY DOES NOT DO: it does not modify, wrap or
 * re-run tests/machine/test_audio_dma.c. ADR-0041 D5 puts that file out
 * of bounds twice over; R0413's 230 checks are evidence precisely
 * because this release does not touch them, and `verify` runs them.
 *
 * TWO MODES:
 *
 *   test_audio_quiescence --generate <dir>
 *       writes <dir>/audio_state_<stem>.golden for every scenario and
 *       exits 0. Used ONCE, from the pre-change build, to create the
 *       frozen files - and used again to prove the generator's own
 *       determinism by generating twice and diffing.
 *
 *   test_audio_quiescence
 *       the mode `verify` runs: every scenario replayed and compared
 *       byte for byte against the frozen file, plus the assertion
 *       groups G2..G9.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Paula.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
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
 * The register map, spelled here rather than imported: a test that
 * takes its oracle from the implementation proves nothing. F-AU2's own
 * printed stride, and node0012's own ADKCON bit numbering.
 * ------------------------------------------------------------------ */
#define DMACON_SET     0x8000u
#define DMACON_DMAEN   0x0200u          /* F-AG5 Table 7-6 bit 9 */
#define DMACON_AUD(x)  ((uint16_t)(1u << (x)))
#define DMACON_AUDMASK 0x020Fu          /* DMAEN + the four AUDxEN */

#define INT_SETCLR     0x8000u
#define INT_AUD(x)     ((uint16_t)(0x0080u << (x)))
#define INT_AUDMASK    0x0780u          /* INTREQ bits 7-10 */

#define ADK_ATVOL(x)   ((uint16_t)(1u << (x)))
#define ADK_ATPER(x)   ((uint16_t)(0x0010u << (x)))

/* The six AUDx selects of channel x, at stride 6 in the decode table. */
#define SEL_LCH(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * (unsigned)(x)))
#define SEL_LCL(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * (unsigned)(x)))
#define SEL_LEN(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * (unsigned)(x)))
#define SEL_PER(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * (unsigned)(x)))
#define SEL_VOL(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * (unsigned)(x)))
#define SEL_DAT(x)  ((uint8_t)(AM_CHIPSET_CUSTOM_AUD0DAT + 6u * (unsigned)(x)))

/* Chip-RAM layout, disjoint from anything the Copper park uses. */
#define SINE_DATA     0x00002000u   /* node02D9's four words     */
#define TABLE_16      0x00002100u   /* node00DA's sixteen words  */
#define BLOCK_A       0x00002400u
#define BLOCK_B       0x00002500u
#define MARK_BASE     0x00003000u   /* W(i) = $A000 + i          */
#define MARK_BASE1    0x00003100u
#define COPPER_PARK   0x00002800u

#define LINE_CCK      227u
#define FRAME_LINES   312u
#define PER_MIN       124u          /* node00DD's own stated minimum */
#define PER_1KHZ      447u          /* node00DF's own worked example */

/* node02D9's own eight samples: 0, 90, 127, 90, 0, -90, -127, -90,
 * "stored in byte address order" (node00DA) - two samples per word.
 * The same four words test_audio_dma.c carries; reused, not copied out
 * of the engine. */
static const uint16_t k_sinewave[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };

/* node00DA's own Table 5-1, sixteen words, thirty-two samples. */
static const uint16_t k_table16[16] = {
    0x6462u, 0x5C53u, 0x4738u, 0x2614u, 0x00ECu, 0xDAC8u, 0xB9ADu, 0xA4ADu,
    0x9C9Eu, 0xA4ADu, 0xB9C8u, 0xDAECu, 0x0014u, 0x2638u, 0x4753u, 0x5C62u
};

/* One machine, static: am_machine_t is 1.3 MB and this file allocates
 * nothing (the coding standard's rule, checked by
 * tests/check_no_dynamic_allocation.sh for src/ and honoured here). */
static am_machine_t g_m;

/* ------------------------------------------------------------------ *
 * Machine helpers - R0413's own idioms, so that a scenario written
 * here and a group written there drive the machine identically.
 * ------------------------------------------------------------------ */
static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m) == AM_OK;
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE) - the
 * R0411 idiom every chipset suite since has used. A Copper running
 * from PC 0 through whatever chip RAM holds is not this release's
 * subject, and its MOVEs could reach the very registers under test.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static void lay_marker_block(am_machine_t *m, uint32_t base, unsigned words)
{
    unsigned i;

    for (i = 0u; i < words; i++) {
        put(m, base + 2u * i, (uint16_t)(0xA000u + i));
    }
}

/* The 18-bit location, composed the way F-AU2/F-14 says the halves
 * compose: LCH bits 18:16, LCL bits 15:1. */
static void set_location(am_machine_t *m, unsigned x, uint32_t address)
{
    chip_write(m, SEL_LCH(x), (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, SEL_LCL(x), (uint16_t)(address & 0xFFFEu));
}

static void set_channel(am_machine_t *m, unsigned x, uint32_t lc,
                        uint16_t len, uint16_t per, uint16_t vol)
{
    set_location(m, x, lc);
    chip_write(m, SEL_LEN(x), len);
    chip_write(m, SEL_PER(x), per);
    chip_write(m, SEL_VOL(x), vol);
}

/* node00E0's own idiom: "When both DMAEN and AUDxEN are set, the DMA
 * will start for channel x". */
static void enable_audio(am_machine_t *m, unsigned x)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_AUD(x)));
}

static void disable_audio(am_machine_t *m, unsigned x)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_AUD(x));
}

/* Machine time advances ONLY through the bus (ADR-0013 D1 / 3(d));
 * nothing here writes timing.hpos or timing.vpos. */
static int elapse1(am_machine_t *m)
{
    return am_bus_elapse(&m->bus, 1u, &m->memory) == AM_OK;
}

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
        if (!elapse1(m)) {
            return 0;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ *
 * THE PREDICATE, in the test's own words (ADR-0041 D1).
 *
 * Computed from state the engine holds for its OWN reasons - the state
 * code, DMACON, and the two period words - and never from aud_quiet
 * itself. That is what makes the soundness check an independent oracle
 * rather than a tautology.
 *
 * aud_on is DMAEN AND AUDxEN (node0170), spelled here because the
 * engine's own aud_on is file-static and unavailable, which is the
 * right way round.
 * ------------------------------------------------------------------ */
static int oracle_aud_on(const am_chipset_t *c, unsigned x)
{
    return (c->dmacon & (uint16_t)DMACON_DMAEN) != 0u
           && (c->dmacon & DMACON_AUD(x)) != 0u;
}

/*
 * [R0559 / ADR-0041 Amendment A1 D2, D5 O7, RATIFIED 2026-11-15: the period
 * counter's field is renamed aud_percnt_stored and is exact only with the
 * deferred countdown's debt; every reader in this suite reads the EXACT
 * counter through am_chipset_aud_percnt (was: the field aud_percnt). What is
 * asserted, and the goldens, are unchanged.]
 */
static int oracle_quiescent(const am_chipset_t *c, unsigned x)
{
    return c->aud_state[x] == (uint8_t)AM_CHIPSET_AUD_IDLE
           && !oracle_aud_on(c, x)
           && am_chipset_aud_percnt(c, x) == c->aud_per[x];
}

/*
 * THE MASK, READ THROUGH ONE ACCESSOR, AND THE PRE-GATE BUILD.
 *
 * The goldens this suite checks against were generated from the engine
 * as it stood BEFORE the gate existed - an engine in which
 * `am_chipset_t` has no `aud_quiet` field at all. That generation has
 * to be REPRODUCIBLE by anyone, or the central oracle of the release is
 * a file nobody can re-derive (Manifest Sec 7.3: Reproducibility). So
 * this file compiles in two configurations, and the only difference
 * between them is the one accessor below:
 *
 *   cc -DAM_R0432_PREGATE ... test_audio_quiescence.c   (at the goldens'
 *       parent commit) - the mask reads 0, the invariant checks are
 *       vacuous, and check mode refuses to run. --generate works.
 *   the ordinary build - the mask is the field, and every mode works.
 *
 * The record stream cannot differ between the two: `quiet_mask` is
 * READ-ONLY, no caller of it writes machine state, and no check-mode
 * group runs under --generate. That is the whole argument, and it is
 * checkable by reading the six call sites.
 */
static uint8_t quiet_mask(const am_chipset_t *c)
{
#if defined(AM_R0432_PREGATE)
    (void)c;
    return 0u;
#else
    return c->aud_quiet;
#endif
}

static int mask_bit(const am_chipset_t *c, unsigned x)
{
    return (quiet_mask(c) & (uint8_t)(1u << x)) != 0u;
}

/* ------------------------------------------------------------------ *
 * THE RECORD (ADR-0041 D4's fixed field order).
 *
 *   cck
 *   channel 0..3: lc len per vol dat ptr lencnt percnt outbuf
 *                 state dr dmasen intreq2 datpend   (D1's own order)
 *   adkcon  dmacon & $020F  intreq & $0780  dma_slot_taken  ipl
 *
 * Lower-case hex, single spaces, no padding, no prefix. A non-OK status
 * from am_chipset_ipl is recorded as `ff`, a value a u8 level can never
 * take.
 * ------------------------------------------------------------------ */
#define RECORD_MAX 1024

static void format_record(const am_machine_t *m, char *out, size_t n)
{
    const am_chipset_t *c = &m->chipset;
    uint8_t level = 0u;
    unsigned x;
    size_t used;
    int written;

    if (am_chipset_ipl(c, &level) != AM_OK) {
        level = 0xFFu;
    }
    written = snprintf(out, n, "%llx", (unsigned long long)m->timing.cck);
    if (written < 0 || (size_t)written >= n) {
        return;
    }
    used = (size_t)written;
    for (x = 0u; x < 4u; x++) {
        written = snprintf(out + used, n - used,
                           " %lx %x %x %x %x %lx %x %x %x %x %x %x %x %x",
                           (unsigned long)c->aud_lc[x],
                           (unsigned)c->aud_len[x],
                           (unsigned)c->aud_per[x],
                           (unsigned)c->aud_vol[x],
                           (unsigned)c->aud_dat[x],
                           (unsigned long)c->aud_ptr[x],
                           (unsigned)c->aud_lencnt[x],
                           (unsigned)am_chipset_aud_percnt(c, x),
                           (unsigned)c->aud_outbuf[x],
                           (unsigned)c->aud_state[x],
                           (unsigned)c->aud_dr[x],
                           (unsigned)c->aud_dmasen[x],
                           (unsigned)c->aud_intreq2[x],
                           (unsigned)c->aud_datpend[x]);
        if (written < 0 || (size_t)written >= n - used) {
            return;
        }
        used += (size_t)written;
    }
    (void)snprintf(out + used, n - used, " %x %x %x %x %x",
                   (unsigned)c->adkcon,
                   (unsigned)(c->dmacon & (uint16_t)DMACON_AUDMASK),
                   (unsigned)(c->intreq & (uint16_t)INT_AUDMASK),
                   (unsigned)c->dma_slot_taken,
                   (unsigned)level);
}

/* ------------------------------------------------------------------ *
 * THE SCENARIOS (ADR-0041 D4).
 *
 * Each is a deterministic register script on a freshly reset machine.
 * `setup` runs once, before the first colour clock; `script` runs
 * BEFORE the am_bus_elapse of the colour clock it names, and writes
 * through am_chipset_custom_write, which costs no machine time - the
 * only idiom under which a register can be written at an exactly known
 * colour clock (R0413's chip_write). The record is taken AFTER the
 * elapse. `script` returns non-zero on any clock on which it wrote,
 * which is what lets the completeness check skip exactly those clocks
 * and no others.
 *
 * Length bound (D4): two PAL frames, 141,648 records. Every scenario
 * below is far inside it; the 100-frame idle run is sampled once per
 * line, as D4 requires.
 * ------------------------------------------------------------------ */
typedef void (*setup_fn)(am_machine_t *m);
typedef int (*script_fn)(am_machine_t *m, uint32_t k);

typedef struct {
    const char *stem;
    const char *title;
    setup_fn setup;
    script_fn script;
    uint32_t length;        /* colour clocks driven */
    int per_line;           /* 1: record only on hpos == 0 */
} scenario_t;

/* --- common openings ------------------------------------------------ */
static void open_machine(am_machine_t *m)
{
    (void)compose(m);
    park_the_copper(m);
}

static void settle_at_line100(am_machine_t *m)
{
    (void)drive_to(m, 100u, 0u);
}

/* --- 1: start - R0413 group 2's driver ------------------------------ */
static void setup_start(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    settle_at_line100(m);
}

static int script_enable0(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* --- 2: cadence - R0413 group 3's driver, channel 1 ----------------- */
static void setup_cadence(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE1, 8u);
    set_channel(m, 1u, MARK_BASE1, 4u, 200u, 0x0040u);
    settle_at_line100(m);
}

static int script_enable1(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 1u);
        return 1;
    }
    return 0;
}

/* --- 3: mainloop - R0413 group 4's second vector -------------------- */
static void setup_mainloop(am_machine_t *m)
{
    unsigned i;

    open_machine(m);
    for (i = 0u; i < 16u; i++) {
        put(m, TABLE_16 + 2u * i, k_table16[i]);
    }
    set_channel(m, 0u, TABLE_16, 16u, (uint16_t)PER_MIN, 0x0040u);
    settle_at_line100(m);
}

/* --- 4: chaining - R0413 group 5's driver --------------------------- */
static void setup_chaining(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, BLOCK_A, 4u);
    lay_marker_block(m, BLOCK_B, 4u);
    set_channel(m, 0u, BLOCK_A, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    settle_at_line100(m);
}

static int script_chaining(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 0u);
        return 1;
    }
    if (k == 100u) {
        /* node00E4's keep-one-step-ahead idiom: the registers are
         * rewritten at the latch interrupt, and the RUNNING block is
         * undisturbed because AUDxLC is read again only at the next
         * restart. */
        set_location(m, 0u, BLOCK_B);
        chip_write(m, SEL_LEN(0u), 2u);
        return 1;
    }
    return 0;
}

/* --- 5: endis - R0413 group 6, DMA off MID-OUTPUT (node00E1) -------- */
static int script_endis(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 0u);
        return 1;
    }
    if (k == 3000u) {
        /* "You can stop the channel by writing a 0 into the AUDxEN bit
         * at any time" - and the channel does NOT leave the main loop
         * until its own exit arc fires. */
        disable_audio(m, 0u);
        return 1;
    }
    if (k == 5000u) {
        enable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* --- 6: direct - R0413 group 7's driver, DMA off throughout --------- */
static void setup_direct(am_machine_t *m)
{
    open_machine(m);
    set_channel(m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    settle_at_line100(m);
}

static int script_direct(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, SEL_DAT(0u), 0x1234u);     /* 000->010, AUDxIR */
        return 1;
    }
    if (k % 200u == 1u) {
        /* the handler that always clears in time (node00F2's own
         * phrase), so the channel stays in the main loop */
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_AUD(0));
        return 1;
    }
    if (k % 200u == 100u) {
        chip_write(m, SEL_DAT(0u), (uint16_t)(0x1000u + (k & 0x0FFFu)));
        return 1;
    }
    return 0;
}

/* --- 7: attach - R0413 group 8's driver ----------------------------- */
static void setup_attach(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    lay_marker_block(m, MARK_BASE1, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    set_channel(m, 1u, MARK_BASE1, 4u, 300u, 0x0040u);
    settle_at_line100(m);
}

static int script_attach(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        /* node0012's own bit numbering: bit x is USE(x)V(x+1), bit 4+x
         * is USE(x)P(x+1). Channel 0 modulates channel 1. */
        chip_write(m, AM_CHIPSET_CUSTOM_ADKCON,
                   (uint16_t)(0x8000u | ADK_ATPER(0u) | ADK_ATVOL(0u)));
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN
                              | DMACON_AUD(0u) | DMACON_AUD(1u)));
        return 1;
    }
    return 0;
}

/* --- 8: sinewave - node02D9's listing ------------------------------- */
static void setup_sinewave(am_machine_t *m)
{
    unsigned i;

    open_machine(m);
    for (i = 0u; i < 4u; i++) {
        put(m, SINE_DATA + 2u * i, k_sinewave[i]);
    }
    /* the listing's own five writes, in the listing's own order */
    set_location(m, 0u, SINE_DATA);
    chip_write(m, SEL_LEN(0u), 4u);
    chip_write(m, SEL_PER(0u), (uint16_t)PER_1KHZ);
    chip_write(m, SEL_VOL(0u), 64u);
    settle_at_line100(m);
}

/* --- 9: peridle - AUDxPER written while idle ------------------------ */
static void setup_idle(am_machine_t *m)
{
    open_machine(m);
    settle_at_line100(m);
}

static int script_peridle(am_machine_t *m, uint32_t k)
{
    if (k == 10u) {
        chip_write(m, SEL_PER(0u), 100u);    /* percnt now stale */
        return 1;
    }
    if (k == 50u) {
        chip_write(m, SEL_PER(0u), 200u);
        return 1;
    }
    if (k == 200u) {
        chip_write(m, SEL_PER(0u), 0u);
        return 1;
    }
    if (k == 300u) {
        /* a VALUE-NEUTRAL write: the definition stays true while D2
         * clears the bit - the over-approximation, on purpose */
        chip_write(m, SEL_VOL(0u), 0x0020u);
        return 1;
    }
    if (k == 400u) {
        /* a DMACON write that touches no audio bit at all */
        chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | 0x0100u));
        return 1;
    }
    return 0;
}

/* --- 10: dmatoggle - DMACON toggled at every clock of a line -------- */
static void setup_toggle(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    settle_at_line100(m);
}

static int script_toggle(am_machine_t *m, uint32_t k)
{
    if (k >= LINE_CCK) {
        return 0;
    }
    if ((k & 1u) == 0u) {
        enable_audio(m, 0u);
    } else {
        disable_audio(m, 0u);
    }
    return 1;
}

/* --- 11: drpending - aud_dr left pending by 001->000 ---------------- */
static int script_drpending(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 0u);
        return 1;
    }
    if (k == 5u) {
        /* before the channel's own slot at hpos $0D: the request is
         * raised and NOT served, and 001->000 leaves it pending */
        disable_audio(m, 0u);
        return 1;
    }
    if (k == 1000u) {
        enable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* --- 12: idle100 - a hundred frames with nothing enabled ------------ */
/* setup_idle, no script, sampled once per line. */

/* --- 13: b1witness - the 011->000 exit at perfin -------------------- */
static void setup_b1(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, 200u, 0x0040u);
    settle_at_line100(m);
}

static int script_b1(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        enable_audio(m, 0u);
        return 1;
    }
    if (k == 2000u) {
        /* AUDxEN off with AUDxIP still pending (nothing ever cleared
         * INTREQ), so the channel takes 011->000 at the next perfin -
         * the literal exit arc, perfin * /AUDxON * AUDxIP */
        disable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* --- 14: attachquiet - a delivery into a QUIESCENT channel x+1 ------ */
static void setup_attachquiet(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    /* channel 1 is never enabled: it sits in 000 with DMA off, and its
     * own idle self-arc reloads percnt from per on the first clock */
    chip_write(m, SEL_PER(1u), 5u);
    settle_at_line100(m);
}

static int script_attachquiet(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_ADKCON,
                   (uint16_t)(0x8000u | ADK_ATPER(0u) | ADK_ATVOL(0u)));
        enable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* --- 15: directip - obligation 6's three cases ---------------------- */
static void setup_directip(am_machine_t *m)
{
    open_machine(m);
    lay_marker_block(m, MARK_BASE, 8u);
    set_channel(m, 0u, MARK_BASE, 4u, 50u, 0x0040u);
    settle_at_line100(m);
}

static int script_directip(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        /* (a) no AUDxIP pending: 000->010 fires INSIDE the write and
         * AUDxIR lands on this same colour clock */
        chip_write(m, SEL_DAT(0u), 0x1111u);
        return 1;
    }
    if (k == 500u) {
        /* (b) AUDxIP is pending by now (the entry's own AUDxIR, never
         * cleared, which also drove the channel back to 000 through
         * the literal 011->000 exit): the write is REFUSED and leaves
         * aud_datpend set */
        chip_write(m, SEL_DAT(0u), 0x2222u);
        return 1;
    }
    if (k == 1000u) {
        /* (c) enabling DMA moves it: 000->001, then 001->101 on the
         * next clock with NO word fetched, because datpend is still
         * set. ADR-0029's behaviour, not this release's. */
        enable_audio(m, 0u);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
static const scenario_t k_scenarios[] = {
    { "start",       "R0413 group 2 - the DMA start sequence",
      setup_start,       script_enable0,     4000u,  0 },
    { "cadence",     "R0413 group 3 - the discard and D9's cadence, channel 1",
      setup_cadence,     script_enable1,     4000u,  0 },
    { "mainloop",    "R0413 group 4 - node00DA's table at node00DD's minimum period",
      setup_mainloop,    script_enable0,     6000u,  0 },
    { "chaining",    "R0413 group 5 - block chaining, node00E4's idiom",
      setup_chaining,    script_chaining,   12000u,  0 },
    { "endis",       "R0413 group 6 - enable, DMA off MID-OUTPUT, re-enable",
      setup_start,       script_endis,       8000u,  0 },
    { "direct",      "R0413 group 7 - direct mode, the per-word interrupt",
      setup_direct,      script_direct,      4000u,  0 },
    { "attach",      "R0413 group 8 - the attach dataflow, channels 0 and 1",
      setup_attach,      script_attach,      8000u,  0 },
    { "sinewave",    "node02D9's sinewave listing, end to end",
      setup_sinewave,    script_enable0,     8000u,  0 },
    { "peridle",     "AUDxPER written while idle - stale, then reloaded",
      setup_idle,        script_peridle,      600u,  0 },
    { "dmatoggle",   "DMACON toggled at EVERY colour clock of one line",
      setup_toggle,      script_toggle,       700u,  0 },
    { "drpending",   "a request left pending by 001->000, then re-enabled",
      setup_start,       script_drpending,   3000u,  0 },
    { "idle100",     "a hundred PAL frames with nothing enabled, per line",
      setup_idle,        NULL,
      100u * FRAME_LINES * LINE_CCK,  1 },
    { "b1witness",   "the B-1 witness: 011->000 at perfin, percnt 1 then per",
      setup_b1,          script_b1,          4000u,  0 },
    { "attachquiet", "an attach delivery into a QUIESCENT channel x+1",
      setup_attachquiet, script_attachquiet, 4000u,  0 },
    { "directip",    "obligation 6: direct mode with and without AUDxIP, then DMA",
      setup_directip,    script_directip,    4000u,  0 }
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
 * The same pass carries the invariant checks, so that soundness is
 * asserted at exactly the colour clocks the golden records and at every
 * one of them.
 * ------------------------------------------------------------------ */
typedef struct {
    uint32_t records;
    int golden_ok;
    uint32_t first_diff;            /* record index, or 0xFFFFFFFF */
    char want[RECORD_MAX];
    char got[RECORD_MAX];
    int sound_ok;                   /* bit set => definition true    */
    uint64_t sound_cck;
    unsigned sound_channel;
    int complete_ok;                /* bit == definition, quiet ticks */
    uint64_t complete_cck;
    unsigned complete_channel;
    uint32_t quiet_ticks;           /* ticks on which no write landed */
} pass_result_t;

static void trim_newline(char *s)
{
    size_t n = strlen(s);

    while (n > 0u && (s[n - 1u] == '\n' || s[n - 1u] == '\r')) {
        s[--n] = '\0';
    }
}

static void run_scenario(const scenario_t *sc, FILE *out, FILE *golden,
                         pass_result_t *r)
{
    char record[RECORD_MAX];
    char line[RECORD_MAX];
    uint32_t k;

    memset(r, 0, sizeof(*r));
    r->golden_ok = 1;
    r->sound_ok = 1;
    r->complete_ok = 1;
    r->first_diff = 0xFFFFFFFFu;

    sc->setup(&g_m);

    if (out != NULL) {
        (void)fprintf(out, "# audio_state_%s - %s\n", sc->stem, sc->title);
        (void)fprintf(out, "# ADR-0041 D4: cck; per channel 0..3 lc len per vol "
                           "dat ptr lencnt percnt outbuf state dr dmasen intreq2 "
                           "datpend; adkcon; dmacon&020f; intreq&0780; "
                           "dma_slot_taken; ipl\n");
    }
    if (golden != NULL) {
        /* the two header lines are part of the frozen bytes */
        int header;

        for (header = 0; header < 2; header++) {
            if (fgets(line, (int)sizeof(line), golden) == NULL) {
                r->golden_ok = 0;
                return;
            }
        }
    }

    for (k = 0u; k < sc->length; k++) {
        int wrote = 0;
        unsigned x;

        if (sc->script != NULL) {
            wrote = sc->script(&g_m, k);
        }
        if (!elapse1(&g_m)) {
            r->golden_ok = 0;
            return;
        }
        if (sc->per_line && g_m.timing.hpos != 0u) {
            continue;
        }

        /* (2) soundness, at EVERY recorded colour clock */
        for (x = 0u; x < 4u; x++) {
            if (mask_bit(&g_m.chipset, x) && !oracle_quiescent(&g_m.chipset, x)) {
                if (r->sound_ok) {
                    r->sound_cck = g_m.timing.cck;
                    r->sound_channel = x;
                }
                r->sound_ok = 0;
            }
        }
        /* (3) completeness, only where nothing landed after aud_tick's
         * point in this tick (ADR-0029 D7's write-ordering contract) */
        if (!wrote) {
            r->quiet_ticks++;
            for (x = 0u; x < 4u; x++) {
                if (mask_bit(&g_m.chipset, x) != oracle_quiescent(&g_m.chipset, x)) {
                    if (r->complete_ok) {
                        r->complete_cck = g_m.timing.cck;
                        r->complete_channel = x;
                    }
                    r->complete_ok = 0;
                }
            }
        }

        format_record(&g_m, record, sizeof(record));
        if (out != NULL) {
            (void)fprintf(out, "%s\n", record);
        }
        if (golden != NULL && r->golden_ok) {
            if (fgets(line, (int)sizeof(line), golden) == NULL) {
                r->golden_ok = 0;
                r->first_diff = r->records;
                (void)snprintf(r->want, sizeof(r->want), "<end of golden>");
                (void)snprintf(r->got, sizeof(r->got), "%s", record);
            } else {
                trim_newline(line);
                if (strcmp(line, record) != 0) {
                    r->golden_ok = 0;
                    r->first_diff = r->records;
                    (void)snprintf(r->want, sizeof(r->want), "%s", line);
                    (void)snprintf(r->got, sizeof(r->got), "%s", record);
                }
            }
        }
        r->records++;
    }
    if (golden != NULL && r->golden_ok) {
        if (fgets(line, (int)sizeof(line), golden) != NULL) {
            r->golden_ok = 0;
            r->first_diff = r->records;
            (void)snprintf(r->want, sizeof(r->want), "%s", line);
            (void)snprintf(r->got, sizeof(r->got), "<end of replay>");
        }
    }
}

/* ------------------------------------------------------------------ */
static void golden_path(char *buf, size_t n, const char *dir, const char *stem)
{
    (void)snprintf(buf, n, "%s/audio_state_%s.golden", dir, stem);
}

static int generate_all(const char *dir)
{
    size_t i;

    for (i = 0u; i < SCENARIO_COUNT; i++) {
        char path[512];
        pass_result_t r;
        FILE *out;

        golden_path(path, sizeof(path), dir, k_scenarios[i].stem);
        out = fopen(path, "w");
        if (out == NULL) {
            printf("  [FAIL] cannot open %s for writing\n", path);
            return 1;
        }
        run_scenario(&k_scenarios[i], out, NULL, &r);
        (void)fclose(out);
        printf("  generated %-32s %8u records\n", path, (unsigned)r.records);
    }
    return 0;
}

/* ================================================================== *
 * G1 - THE GOLDENS, and G2/G3 - the invariant in its two parts
 * ================================================================== */
static void test_group1_the_goldens(void)
{
    size_t i;

    printf("test_group1_the_goldens_and_the_invariant\n");

    for (i = 0u; i < SCENARIO_COUNT; i++) {
        char path[512];
        char label[768];
        pass_result_t r;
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
        run_scenario(&k_scenarios[i], NULL, g, &r);
        (void)fclose(g);

        (void)snprintf(label, sizeof(label),
                       "*** audio_state_%s reproduces BYTE FOR BYTE the golden the "
                       "PRE-R0432 engine wrote (%s; %u records)",
                       k_scenarios[i].stem, k_scenarios[i].title,
                       (unsigned)r.records);
        CHECK(r.golden_ok, label);
        if (!r.golden_ok && r.first_diff != 0xFFFFFFFFu) {
            printf("         first difference at record %u\n", (unsigned)r.first_diff);
            printf("         golden: %s\n", r.want);
            printf("         replay: %s\n", r.got);
        }

        (void)snprintf(label, sizeof(label),
                       "*** SOUNDNESS holds at every one of %s's %u recorded colour "
                       "clocks: a SET bit implies its definition (state 000, DMA off, "
                       "percnt == per)", k_scenarios[i].stem, (unsigned)r.records);
        CHECK(r.sound_ok, label);
        if (!r.sound_ok) {
            printf("         first unsound bit: cck %llu, channel %u\n",
                   (unsigned long long)r.sound_cck, r.sound_channel);
        }

        (void)snprintf(label, sizeof(label),
                       "COMPLETENESS holds on %s's %u ticks with no write after "
                       "aud_tick's point: the bit EQUALS its definition",
                       k_scenarios[i].stem, (unsigned)r.quiet_ticks);
        CHECK(r.complete_ok, label);
        if (!r.complete_ok) {
            printf("         first incomplete bit: cck %llu, channel %u\n",
                   (unsigned long long)r.complete_cck, r.complete_channel);
        }
    }
}

/* ================================================================== *
 * G4 - the reset value, asserted DIRECTLY (obligation 2, attempt 2's
 *      C-2: soundness alone cannot catch a reset that leaves the mask
 *      0 - nothing is set, so nothing can be unsound, and the only
 *      symptom is a saving that silently is not there)
 * ================================================================== */
static void test_group4_reset(void)
{
    unsigned x;
    int all_defined = 1;

    printf("test_group4_reset\n");

    CHECK(compose(&g_m), "a machine composes");
    CHECK(quiet_mask(&g_m.chipset) == 0x0Fu,
          "*** aud_quiet is 0x0F on a freshly composed machine: after reset every "
          "channel is in 000 (ADR-0029 D1's reset values), DMACON is 0 so AUDxON is "
          "false, and percnt == per == 0 - all three terms of the definition hold for "
          "all four channels");
    for (x = 0u; x < 4u; x++) {
        if (!oracle_quiescent(&g_m.chipset, x)) {
            all_defined = 0;
        }
    }
    CHECK(all_defined,
          "and the definition itself agrees for all four channels, computed from "
          "aud_state/DMACON/percnt/per rather than read out of the mask");

    /* a machine driven into a NOT-quiescent state, then reset: the
     * assertion must not be running on an already-clean mask - the
     * R0431 test-authoring lesson, applied before it could bite */
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    chip_write(&g_m, SEL_PER(1u), 777u);
    CHECK(elapse1(&g_m) && quiet_mask(&g_m.chipset) != 0x0Fu,
          "with channel 0 started and channel 1's period just written, the mask is NOT "
          "0x0F - so the reset check below runs on a dirty mask");
    /*
     * am_chipset_reset DIRECTLY, and NOT through am_machine_reset - the
     * distinction is this group's whole point and it is a
     * test-authoring bug this suite had and mutation testing found
     * (Gate 3 notes Sec 5). am_machine_reset ends with am_cpu_reset,
     * whose four reset-vector bus cycles cost EIGHT COLOUR CLOCKS; on
     * every one of them aud_tick runs (the mask is not 0x0F, so there
     * is no early return) and aud_requiet re-derives all four bits. A
     * mask left at 0 by a mutated reset line is therefore REPAIRED
     * before an assertion taken after am_machine_reset can see it, and
     * the mutation survives. Taken here, with no colour clock in
     * between, it does not - which is exactly what ADR-0041 D5
     * obligation 2 asks for when it says "directly".
     */
    CHECK(am_chipset_reset(&g_m.chipset) == AM_OK, "the chipset is reset directly");
    CHECK(quiet_mask(&g_m.chipset) == 0x0Fu,
          "*** and am_chipset_reset puts the mask back to 0x0F with its own explicit "
          "line, WITH NO COLOUR CLOCK IN BETWEEN - a field left out of reset keeps its "
          "pre-reset value, and one omission is a non-deterministic machine. Soundness "
          "cannot catch this (an unset bit claims nothing) and neither can any check "
          "taken after a tick, so it is asserted at the instant reset returns");

    /* and the machine-level reset, which is a different claim: after
     * am_machine_reset the mask is 0x0F too - here it may have been
     * re-derived by the CPU's own reset cycles rather than written, and
     * the message says so rather than implying more than it tests */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    set_channel(&g_m, 2u, MARK_BASE, 4u, 999u, 0x0040u);
    CHECK(drive_to(&g_m, 60u, 0u) && quiet_mask(&g_m.chipset) == 0x0Fu,
          "a machine that has only ever written registers of an idle channel settles "
          "back to 0x0F on its own");
    enable_audio(&g_m, 2u);
    CHECK(elapse1(&g_m) && quiet_mask(&g_m.chipset) != 0x0Fu, "channel 2 starts");
    CHECK(am_machine_reset(&g_m) == AM_OK && quiet_mask(&g_m.chipset) == 0x0Fu,
          "and after am_machine_reset the mask reads 0x0F - written by the chipset's "
          "own reset and, for the eight colour clocks the CPU's reset-vector fetches "
          "cost, re-derivable anyway");
}

/* ================================================================== *
 * G5 - THE THREE EXITS INTO 000, SEPARATELY (obligation 7; attempt 1's
 *      B-1 and attempt 2's C-3, which found the ADR's first form of
 *      this obligation false for two of the three)
 * ================================================================== */

/* Steps one colour clock at a time until channel 0 reaches `want`, or
 * the budget runs out. Returns the number of clocks taken, or 0. */
static uint32_t step_until_state(am_machine_t *m, unsigned x, uint8_t want,
                                 uint32_t budget)
{
    uint32_t k;

    for (k = 1u; k <= budget; k++) {
        if (!elapse1(m)) {
            return 0u;
        }
        if (m->chipset.aud_state[x] == want) {
            return k;
        }
    }
    return 0u;
}

static void test_group5_the_three_exits(void)
{
    uint32_t took;

    printf("test_group5_the_three_exits_into_000\n");

    /* ---- 011->000 at perfin: percnt is 1, and DIFFERS from per ---- */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 200u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_OUT_LO, 4000u);
    CHECK(took != 0u, "channel 0 reaches 011, the main loop's low-byte state");
    /* AUDxEN off with AUDxIP still pending: the literal exit arc,
     * perfin * /AUDxON * AUDxIP (ADR-0029 D2, F-2) */
    disable_audio(&g_m, 0u);
    CHECK((g_m.chipset.intreq & INT_AUD(0)) != 0u,
          "AUD0IP is pending - nothing has cleared INTREQ - which is what makes the "
          "011->000 exit reachable at all");
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_IDLE, 4000u);
    CHECK(took != 0u, "and the channel exits to 000 at the next perfin");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 0) == 1u && g_m.chipset.aud_per[0] == 200u,
          "*** ON THE EXIT CLOCK aud_percnt READS 1 and aud_per READS 200: the exit arc "
          "carries NO actions (ADR-0029 D2) and 011->000 fires AT perfin, so a channel "
          "ENTERS 000 with a stale period counter - the fact attempt 1's B-1 found the "
          "equivalence proof missing");
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "*** so the channel is NOT quiescent on the exit clock: the third term of the "
          "predicate (percnt == per) is false, and the idle self-arc's percntrld on the "
          "NEXT clock is real work the ungated model performs");
    CHECK(elapse1(&g_m) && am_chipset_aud_percnt(&g_m.chipset, 0) == g_m.chipset.aud_per[0],
          "one colour clock later the idle self-arc has reloaded it: percnt == per");
    CHECK(mask_bit(&g_m.chipset, 0u),
          "*** and only THEN does the bit go up - the re-derivation after the arc, the "
          "one place a bit is ever SET");

    /* ---- 001->000: percnt == per ALREADY, quiescent on the exit ---- */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 200u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_DMA_START, 100u);
    CHECK(took != 0u, "channel 0 takes 000->001 at the very next colour clock");
    disable_audio(&g_m, 0u);
    CHECK(elapse1(&g_m)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "clearing AUD0EN takes the 001->000 exit");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 0) == g_m.chipset.aud_per[0],
          "*** and here aud_percnt ALREADY EQUALS aud_per: no arc between the 000->001 "
          "load (percntrld) and this exit touched the counter");
    CHECK(mask_bit(&g_m.chipset, 0u),
          "*** so the channel is quiescent ON THE EXIT CLOCK ITSELF - the distinction "
          "Gate 2 attempt 2's C-3 made, and the reason obligation 7 states the three "
          "exits separately instead of as one rule");
    CHECK(g_m.chipset.aud_dr[0] == 1u,
          "the request the 000->001 arc raised is STILL PENDING across the exit - "
          "unserved, because the exit happened before the channel's own slot");

    /* ---- 101->000: percnt == per ALREADY too ---- */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 200u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD, 400u);
    CHECK(took != 0u, "channel 0 reaches 101, the pipelining discard");
    disable_audio(&g_m, 0u);
    CHECK(elapse1(&g_m)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "clearing AUD0EN takes the 101->000 exit");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 0) == g_m.chipset.aud_per[0],
          "*** aud_percnt EQUALS aud_per here as well: 001->101 carries no percntrld "
          "and no percount");
    CHECK(mask_bit(&g_m.chipset, 0u),
          "*** so this exit too is quiescent on the exit clock itself");
}

/* ================================================================== *
 * G6 - AUDxPER written while idle (obligation 7's first half)
 * ================================================================== */
static void test_group6_per_while_idle(void)
{
    printf("test_group6_audxper_while_idle\n");

    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    CHECK(mask_bit(&g_m.chipset, 0u) && oracle_quiescent(&g_m.chipset, 0u),
          "channel 0 is quiescent: 000, DMA off, percnt == per == 0");

    chip_write(&g_m, SEL_PER(0u), 1234u);
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "*** the AUDxPER write CLEARS the bit at the write site: the value the idle "
          "self-arc reloads has changed, so the next tick's arc must perform that "
          "reload exactly when the ungated model would (F-AQ6)");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 0) == 0u && g_m.chipset.aud_per[0] == 1234u,
          "*** and aud_percnt is STALE immediately after the write - in BOTH models: "
          "the ungated engine reloads at the NEXT tick, never inside the write. That is "
          "why ADR-0041 rejected alternative (D), which would have reloaded one tick "
          "early and been observable");
    CHECK(elapse1(&g_m) && am_chipset_aud_percnt(&g_m.chipset, 0) == 1234u,
          "one colour clock later the idle self-arc has performed percntrld");
    CHECK(mask_bit(&g_m.chipset, 0u),
          "and the re-derivation after the arc puts the bit back up");

    /* the over-approximation, on purpose: a value-neutral write */
    chip_write(&g_m, SEL_VOL(0u), 0x0020u);
    CHECK(!mask_bit(&g_m.chipset, 0u) && oracle_quiescent(&g_m.chipset, 0u),
          "*** an AUDxVOL write clears the bit although the DEFINITION stays true - D2's "
          "six-register rule is deliberately OVER-APPROXIMATE, which is the safe "
          "direction and the reason COMPLETENESS is the conditional half of the "
          "invariant while SOUNDNESS is the one that holds at every instant");
    CHECK(elapse1(&g_m) && mask_bit(&g_m.chipset, 0u),
          "and one arc later the bit is back: the cost of the over-approximation is one "
          "extra arc evaluation per write, never one per colour clock");
}

/* ================================================================== *
 * G7 - DIRECT MODE (obligation 6, completed by attempt 2's C-5)
 * ================================================================== */
static void test_group7_direct_mode(void)
{
    printf("test_group7_direct_mode\n");

    /* (a) no AUDxIP pending: the arc fires INSIDE the write */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    CHECK(mask_bit(&g_m.chipset, 0u), "channel 0 is quiescent before the write");
    chip_write(&g_m, SEL_DAT(0u), 0x1234u);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI,
          "*** an AUDxDAT write with DMA off and no interrupt pending takes 000->010 "
          "INSIDE THE WRITE - the direct-mode entry is WRITE-TRIGGERED (F-AQ3, "
          "node00F2: \"transfer to the main loop occurs immediately after data is "
          "written by the processor\"), which is why a gate over the TICK cannot miss "
          "it");
    CHECK((g_m.chipset.intreq & INT_AUD(0)) != 0u,
          "and AUDxIR lands on that same colour clock, as the 000->010 arc's action "
          "list ends");
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "*** and the bit is CLEAR: the AUDxDAT write site cleared it, so the channel's "
          "arcs run again from the very next colour clock");

    /* (b) AUDxIP pending: the write is refused and leaves datpend */
    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ,
               (uint16_t)(INT_SETCLR | INT_AUD(0)));
    CHECK(elapse1(&g_m) && mask_bit(&g_m.chipset, 0u),
          "an INTREQ write does NOT clear the mask (F-AQ5(c)): aud_ip gates only the "
          "write-triggered entry and the main-loop exits, and the channel stays "
          "quiescent");
    chip_write(&g_m, SEL_DAT(0u), 0x2222u);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE
              && g_m.chipset.aud_datpend[0] == 1u,
          "*** with AUDxIP pending the 000->010 arc's cause is false: the write is a "
          "holding-latch reload that sets aud_datpend and leaves the channel in 000");
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "the write still cleared the bit - the six-register rule has no exceptions, "
          "which is what makes it checkable against the write case");
    CHECK(elapse1(&g_m) && mask_bit(&g_m.chipset, 0u),
          "*** and the channel RE-QUIESCES after one arc: aud_datpend is computed but "
          "never read by the IDLE case, so it needs no term in the predicate (Gate 2 "
          "attempt 2's W7)");

    /* (c) enabling DMA moves it, and datpend drives 001->101 with no
     * fetch - ADR-0029's behaviour, identical in both models */
    enable_audio(&g_m, 0u);
    CHECK(quiet_mask(&g_m.chipset) == 0u,
          "*** the DMACON write clears ALL FOUR bits - the cheap, over-approximate rule: "
          "AUDxON depends on DMAEN and AUDxEN, both in this one register");
    CHECK(elapse1(&g_m)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_DMA_START,
          "the channel takes 000->001 at the next colour clock");
    CHECK(elapse1(&g_m)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD
              && g_m.chipset.aud_dat[0] == 0x2222u,
          "*** and 001->101 fires on the clock after that with NO WORD FETCHED, driven "
          "by the aud_datpend the REFUSED write left set - which is why obligation 6 "
          "says \"until the next AUDxDAT write OR until DMA is enabled\". ADR-0029's "
          "behaviour, not this release's (attempt 2's C-5)");
}

/* ================================================================== *
 * G8 - DMA OFF MID-OUTPUT (obligation 5, node00E1) - the case a gate
 *      keyed on DMAEN would break, and the case ADR-0029's own comment
 *      exists to protect
 * ================================================================== */
static void test_group8_dma_off_mid_output(void)
{
    uint32_t took;
    unsigned arcs_ran = 0u;
    unsigned i;
    uint16_t before;

    printf("test_group8_dma_off_mid_output\n");

    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_OUT_HI, 4000u);
    CHECK(took != 0u, "channel 0 reaches the main loop");
    /* clear the interrupt first, so the exit arc's AUDxIP cause is
     * false and the channel MUST stay in the main loop */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_AUD(0));
    disable_audio(&g_m, 0u);
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "*** a channel in 010 with its DMA just turned off is NOT quiescent: the gate "
          "is keyed on the channel's STATE, never on DMAEN or on SPREN's shape");
    before = am_chipset_aud_percnt(&g_m.chipset, 0);
    for (i = 0u; i < 10u; i++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (am_chipset_aud_percnt(&g_m.chipset, 0) != (uint16_t)(before - 1u)) {
            break;
        }
        before = am_chipset_aud_percnt(&g_m.chipset, 0);
        arcs_ran++;
    }
    CHECK(arcs_ran == 10u,
          "*** and its arcs KEEP RUNNING with DMA off - the period counter counts down "
          "one per colour clock exactly as before. \"You can stop the channel by "
          "writing a 0 into the AUDxEN bit at any time\" (node00E1), and \"if the "
          "channel is disabled for a very short time it may stay on and thus continue "
          "from where it left off\" - which is a MECHANISM, not a timer");
    CHECK(!mask_bit(&g_m.chipset, 0u),
          "the bit stays down for every one of those clocks: the re-derivation after "
          "each arc reads the state, and 010 is not 000");
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_IDLE, 800u);
    CHECK(took == 0u,
          "*** and it is STILL in the main loop 800 colour clocks after the disable - "
          "more than two sampling periods (2 x PER = 600). With AUDxIP clear at the "
          "first word boundary the exit arc's cause (perfin * /AUDxON * AUDxIP) is "
          "false, so the channel takes 011->010 instead and keeps going; an early "
          "return keyed on the ENABLE would have frozen it on the disable clock. That "
          "is node00E1's case and the one ADR-0029's \"no enable gate\" sentence "
          "protects");
    took = step_until_state(&g_m, 0u, (uint8_t)AM_CHIPSET_AUD_IDLE, 2000u);
    CHECK(took != 0u,
          "*** and it leaves through ITS OWN EXIT ARC in the end, at a word boundary - "
          "once the manual-mode word interrupt the 011->010 arc raises (napnav * "
          "/AUDxON) has made AUDxIP true again. \"If the channel is disabled for a very "
          "short time (less than two sampling periods) it may stay on\" (node00E1) is a "
          "MECHANISM in this model, not a timer");
    CHECK(mask_bit(&g_m.chipset, 0u) || !oracle_quiescent(&g_m.chipset, 0u),
          "and the mask agrees with the definition on the exit clock, whichever way the "
          "third term falls");
}

/* ================================================================== *
 * G9 - THE ATTACH DELIVERY INTO A QUIESCENT CHANNEL x+1
 *      (ADR-0041 D2's dependency (iii); Gate 2 attempt 2's W4 and C-1,
 *      the witness that made ADR-0029 D7's "the order is FREE" false)
 * ================================================================== */
static void test_group9_attach_into_a_quiescent_channel(void)
{
    uint32_t k;
    int seen_delivery = 0;
    int same_clock = 0;
    uint16_t delivered = 0u;
    uint16_t dat0 = 0u;
    uint16_t per1_before;

    printf("test_group9_attach_into_a_quiescent_channel\n");

    CHECK(compose(&g_m), "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, 300u, 0x0040u);
    chip_write(&g_m, SEL_PER(1u), 5u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(0x8000u | ADK_ATPER(0u) | ADK_ATVOL(0u)));
    CHECK(elapse1(&g_m) && mask_bit(&g_m.chipset, 1u),
          "channel 1 is QUIESCENT - never enabled, in 000, and its idle self-arc has "
          "reloaded percnt from per");
    CHECK(mask_bit(&g_m.chipset, 1u) && g_m.chipset.adkcon != 0u,
          "*** and an ADKCON write does NOT clear its bit (F-AQ5(b)): the attach bits "
          "are read only by the main-loop arcs and by aud_attach, never by a channel in "
          "000, and an attach bit's CONSEQUENCE arrives as a PER/VOL write through the "
          "write path");
    enable_audio(&g_m, 0u);

    per1_before = g_m.chipset.aud_per[1];
    for (k = 0u; k < 4000u; k++) {
        if (!elapse1(&g_m)) {
            break;
        }
        if (g_m.chipset.aud_per[1] != per1_before) {
            seen_delivery = 1;
            /* W4: the receiving channel's own 000 self-arc is a RELOAD
             * POINT and it is in THIS colour clock, because aud_tick
             * runs the channels in ASCENDING order and reads the mask
             * per iteration */
            same_clock = (am_chipset_aud_percnt(&g_m.chipset, 1) == g_m.chipset.aud_per[1]);
            delivered = g_m.chipset.aud_per[1];
            dat0 = g_m.chipset.aud_dat[0];
            break;
        }
        per1_before = g_m.chipset.aud_per[1];
    }
    CHECK(seen_delivery,
          "channel 0's attach-PERIOD delivery reaches channel 1's AUDxPER latch "
          "(pbufld2 at 010->011, ADR-0029 D4)");
    CHECK(seen_delivery && delivered == dat0,
          "and the word delivered is the modulator's own holding latch, which is what "
          "node00E7 says goes into the next channel's back-up latch");
    CHECK(same_clock,
          "*** THE DELIVERY AND THE RECEIVING CHANNEL'S OWN RELOAD ARC LAND IN THE SAME "
          "COLOUR CLOCK: aud_per[1] takes the delivered word AND aud_percnt[1] is "
          "reloaded from it on that same clock. That is only true because aud_tick runs "
          "the channels in ASCENDING order and reads aud_quiet PER ITERATION - channel "
          "0's delivery, routed through am_chipset_custom_write, clears channel 1's bit "
          "BEFORE channel 1's own iteration reads the mask. Reversing the loop diverges "
          "guest-observably (Gate 2 attempt 2's witness), which is why ADR-0029 D7's "
          "\"their order among themselves is FREE\" was AMENDED by the same act that "
          "ratified ADR-0041");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 1) == g_m.chipset.aud_per[1],
          "and after that clock the two agree again, so the channel is quiescent by the "
          "definition once more");
}

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--generate") == 0) {
        printf("=== R0432 audio-state golden generator (ADR-0041 D4) ===\n");
        printf("    fifteen scenarios into %s\n\n", argv[2]);
        return generate_all(argv[2]);
    }
    if (argc > 1) {
        printf("usage: %s [--generate <dir>]\n", argv[0]);
        return 2;
    }

#if defined(AM_R0432_PREGATE)
    /*
     * The pre-gate build exists only to write the goldens from the
     * engine as it stood before the gate. It cannot check anything: the
     * mask it would check does not exist. Refusing is the honest
     * outcome; returning 0 would be a green run that asserted nothing.
     */
    printf("this is the PRE-GATE build (-DAM_R0432_PREGATE): only "
           "--generate <dir> is available\n");
    return 2;
#endif
    printf("=== R0432 Audio quiescence gate - the equivalence, at every colour "
           "clock (ADR-0041) ===\n\n");

    test_group1_the_goldens();
    printf("\n");
    test_group4_reset();
    printf("\n");
    test_group5_the_three_exits();
    printf("\n");
    test_group6_per_while_idle();
    printf("\n");
    test_group7_direct_mode();
    printf("\n");
    test_group8_dma_off_mid_output();
    printf("\n");
    test_group9_attach_into_a_quiescent_channel();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
