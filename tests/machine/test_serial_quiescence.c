/*
 * test_serial_quiescence.c
 *
 * Host-Side Automated Validation for R0434 - Real-Time Fidelity
 * Recovery, RTF-3's third release: THE SERIAL QUIESCENCE GATE
 * (ADR-0043, RATIFIED by Francesco 2026-09-04, "ok ratifico"). Same
 * tiny, dependency-free [PASS]/[FAIL] style as every other test file
 * here.
 *
 * WHAT IS UNDER TEST, and why this suite does not look like the others.
 * R0434 changes NOTHING a program can observe. Its whole content is an
 * EQUIVALENCE, in two halves:
 *
 *   a transmitter AT REST - ser_tsr == $0001, ser_dat == 0,
 *   ser_tx_cnt == 0 - spends its colour clock performing
 *   `ser_tx_cnt = 0`, an assignment that is a no-op exactly when the
 *   third term holds;
 *
 *   a receiver HUNTING ON AN UNCHANGED PIN - ser_rx_cnt == 0,
 *   ser_rx_prev == ser_rxd - spends its colour clock performing
 *   `ser_rx_prev = ser_rxd`, an assignment that is a no-op exactly
 *   when the second term holds.
 *
 * So a suite that asserted new behaviour would be asserting the wrong
 * thing. This one tries to FALSIFY the equivalence, with four
 * instruments:
 *
 *   1. THE SERIAL-STATE GOLDEN (ADR-0043 D4, the release's specified
 *      artifact). Eighteen deterministic scenarios, one record per
 *      sampled colour clock, fifteen columns per record: cck, the
 *      ELEVEN ADR-0032 D1 scalars in D1's own order, INTREQ's TBE and
 *      RBF bits, the TXD level am_chipset_serial_tx reports, and the
 *      IPL the chipset presents. The files under
 *      tests/machine/frozen/ were GENERATED FROM THE UNMODIFIED
 *      ENGINE, in their own commit whose parent is the last commit
 *      before any engine edit, and every later build must reproduce
 *      them BYTE FOR BYTE. That is the whole proof, and it is a proof
 *      the implementation cannot influence: the oracle is a file
 *      written by the code the change replaces.
 *
 *      `ser_quiet` is DELIBERATELY ABSENT from the record. The golden's
 *      entire value is that the engine which wrote it had no such
 *      field.
 *
 *   2. THE INVARIANT, IN BOTH DIRECTIONS (ADR-0043 D5 obligation 2).
 *      At every RECORDED colour clock - i.e. at every post-tick
 *      instant - each bit EQUALS its definition, because both bits are
 *      pure functions re-derived at their own arc's site: if a bit was
 *      0 the arc ran and the helper re-derived it, and if it was 1
 *      nothing ran and nothing its predicate reads could have changed.
 *      At the MID-INSTANTS - after the setup and after every script
 *      step, between two ticks - only SOUNDNESS (bit => predicate) is
 *      asserted, and the reason is stated rather than glossed: D2 makes
 *      the SERDAT clear UNCONDITIONAL, so a value-neutral write -
 *      SERDAT $0000 while the transmitter is ALREADY at rest, which
 *      scenario `serdatidle` performs on purpose - leaves bit 0 at 0
 *      with its predicate still true until the next tick puts it back.
 *      That is over-approximation in the SAFE direction, the same
 *      direction R0432 took; the unsafe one - a set bit whose
 *      definition is false - is what soundness forbids at every
 *      instant.
 *
 *   3. THE NAMED CASES of ADR-0043 D5's obligations 4, 5 and 6, and the
 *      reset value asserted DIRECTLY on both reset paths: soundness
 *      alone would not catch a reset that left a bit 0 - nothing would
 *      be set, so nothing could be unsound - and the only symptom would
 *      be a saving that silently is not there.
 *
 *   4. THE STRUCTURAL SITE COUNT over src/machine/am_chipset.c's own
 *      text (D5): `ser_quiet` cleared in exactly TWO places and set in
 *      exactly FOUR, with the two `|=`-only helpers called only from
 *      ser_tick. THIS IS THE FIRST SOURCE-TEXT SITE COUNT INSIDE A C
 *      SUITE FOR AN ENGINE FLAG IN THIS PROJECT, and it is stated as
 *      such: the project's only precedent for a constraint of this
 *      SHAPE is R0433's check_denise_structure.sh check (15), a shell
 *      script, and the only precedent for the MECHANISM is
 *      test_cpu_move_matrix.c's AM_SOURCE_DIR read of the opcode
 *      table. No serial structural script exists and creating a fourth
 *      engine script is new scope (Manifest Sec 6.5).
 *
 * THE ORACLES, and none of them is this implementation:
 *
 *   - ADR-0043 D1's TWO PREDICATES, spelled here in the test's own
 *     words from the chipset's public fields and never read out of the
 *     engine's own flag.
 *   - THE PRE-CHANGE ENGINE ITSELF, frozen into the goldens.
 *   - node01A1's own rule (RATE + 1) for the bit interval, from which
 *     the 372 colour clocks of obligation 4 are computed rather than
 *     asserted.
 *
 * WHAT THIS SUITE DELIBERATELY DOES NOT DO: it does not modify, wrap or
 * re-run tests/machine/test_serial_uart.c. ADR-0043 D5 and the release
 * document both put that file out of bounds; R0417's 111 checks are
 * evidence precisely because this release does not touch them, and
 * `verify` runs them. Its group 8 also carries, for free, the
 * cross-machine memcmp that covers `ser_quiet`'s determinism under
 * 70,824 seam calls.
 *
 * TWO MODES:
 *
 *   test_serial_quiescence --generate <dir>
 *       writes <dir>/serial_state_<stem>.golden for every scenario and
 *       exits 0. Used ONCE, from the pre-change build, to create the
 *       frozen files - and used again to prove the generator's own
 *       determinism by generating twice and diffing.
 *
 *   test_serial_quiescence
 *       the mode `verify` runs: every scenario replayed and compared
 *       byte for byte against the frozen file, plus the assertion
 *       groups G2..G8.
 *
 * PAL IS THE PROFILE THROUGHOUT except for `g7ntsc`, which is R0417
 * group 7's own NTSC arm.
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
 * The constants, spelled from the sources rather than imported from
 * the implementation - R0417's own discipline, kept.
 * ------------------------------------------------------------------ */
#define SERPER_9600   371u          /* node01A1's own worked figure    */
#define BIT_CCK_9600  372u          /* (RATE + 1), node01A1's rule     */
#define RX_RATE       7u            /* a short interval keeps it quick */
#define RX_INTERVAL   8u            /* (RATE + 1), the same rule       */

#define SERPER_LONG   0x8000u
#define TSR_IDLE      0x0001u       /* node01A4/Figure 8-12            */

#define INT_TBE       0x0001u
#define INT_RBF       0x0800u
#define INT_SETCLR    0x8000u
#define INT_INTEN     0x4000u
#define INT_SERMASK   0x0801u       /* the two bits the record carries */

#define ADK_SET       0x8000u
#define ADK_UARTBRK   0x0800u

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_BPLEN  0x0100u
#define DMACON_COPEN  0x0080u
#define DMACON_SPREN  0x0020u
#define DMACON_DSKEN  0x0010u

#define COPPER_PARK   0x00002800u

/* R0417's four transmit anchors. */
#define ANCHOR_A      0x01ABu       /* ten bit times   */
#define ANCHOR_B      0x0100u       /* ten bit times   */
#define ANCHOR_C      0x03ABu       /* eleven bit times*/
#define ANCHOR_D      0x0001u       /* two bit times   */

/* The two bits of ADR-0043 D1's mask. */
#define QUIET_TX      0x01u
#define QUIET_RX      0x02u
#define QUIET_BOTH    0x03u

static am_machine_t g_m;

/* ------------------------------------------------------------------ *
 * Machine-path helpers (R0413's and R0417's own idioms)
 * ------------------------------------------------------------------ */
static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE), the
 * R0411 idiom every chipset suite since has used: a Copper running from
 * PC 0 through whatever chip RAM happens to hold could reach $030 and
 * $032, the very registers these scenarios script.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static int elapse1(am_machine_t *m)
{
    return am_bus_elapse(&m->bus, 1u, &m->memory) == AM_OK;
}

static int compose_pal(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m) == AM_OK;
}

static int compose_ntsc(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init_with_profile(m, &am_machine_profile_a500_ntsc) == AM_OK;
}

/* ------------------------------------------------------------------ *
 * THE TWO PREDICATES - ADR-0043 D1, in the test's own words.
 *
 * Computed from am_chipset_t's public serial scalars. Nothing here
 * reads `ser_quiet`; that is the point.
 * ------------------------------------------------------------------ */
static int oracle_tx_quiet(const am_chipset_t *c)
{
    return c->ser_tsr == (uint16_t)TSR_IDLE
           && c->ser_dat == 0u
           && c->ser_tx_cnt == 0u;
}

static int oracle_rx_quiet(const am_chipset_t *c)
{
    return c->ser_rx_cnt == 0u
           && c->ser_rx_prev == c->ser_rxd;
}

/* ------------------------------------------------------------------ *
 * THE FOUR TERMS, AND WHICH OF THEM IS LOAD-BEARING (G9).
 *
 * A term of a predicate is load-bearing only if some reachable instant
 * makes it the SOLE reason the predicate is false; a term with no such
 * instant is REDUNDANT DEFENCE - true and worth keeping for the reader
 * (Manifest Sec 7.2, and ADR-0042's own `den_out` paragraph is the
 * house precedent), but not something any behavioural test can pin.
 * These four counters, accumulated over every post-tick instant of
 * every scenario, say which is which as a MEASURED fact instead of an
 * argued one - and they exist because Gate 3's mutation run found that
 * ADR-0043 D5 obligation 8 predicts a witness for two terms that
 * cannot have one. See the Gate 3 notes.
 * ------------------------------------------------------------------ */
#define TERM_TX_TSR   0u
#define TERM_TX_DAT   1u
#define TERM_TX_CNT   2u
#define TERM_RX_CNT   3u
#define TERM_RX_PREV  4u
#define TERM_COUNT    5u

static uint64_t g_term_witness[TERM_COUNT];

static void note_terms(const am_chipset_t *c)
{
    /* TX: the sole falsifier, term by term */
    if (c->ser_dat == 0u && c->ser_tx_cnt == 0u
            && c->ser_tsr != (uint16_t)TSR_IDLE) {
        g_term_witness[TERM_TX_TSR]++;
    }
    if (c->ser_tsr == (uint16_t)TSR_IDLE && c->ser_tx_cnt == 0u
            && c->ser_dat != 0u) {
        g_term_witness[TERM_TX_DAT]++;
    }
    if (c->ser_tsr == (uint16_t)TSR_IDLE && c->ser_dat == 0u
            && c->ser_tx_cnt != 0u) {
        g_term_witness[TERM_TX_CNT]++;
    }
    /* RX: the same, for its two terms */
    if (c->ser_rx_prev == c->ser_rxd && c->ser_rx_cnt != 0u) {
        g_term_witness[TERM_RX_CNT]++;
    }
    if (c->ser_rx_cnt == 0u && c->ser_rx_prev != c->ser_rxd) {
        g_term_witness[TERM_RX_PREV]++;
    }
}

/*
 * THE MASK, READ THROUGH ONE ACCESSOR, AND THE PRE-GATE BUILD.
 *
 * The goldens this suite checks against were generated from the engine
 * as it stood BEFORE the gate existed - an engine in which
 * am_chipset_t has no `ser_quiet` field at all. That generation has to
 * be REPRODUCIBLE by anyone, or the central oracle of the release is a
 * file nobody can re-derive (Manifest Sec 7.3: Reproducibility). So
 * this file compiles in two configurations, and the only difference
 * between them is the accessor below:
 *
 *   cc -DAM_R0434_PREGATE ... test_serial_quiescence.c  (at the
 *       goldens' parent commit) - the mask reads a constant, the
 *       invariant checks are vacuous, and check mode REFUSES to run.
 *       --generate works.
 *   the ordinary build - the mask is the field, and every mode works.
 *
 * The record stream cannot differ between the two: quiet_mask is
 * READ-ONLY, no caller of it writes machine state, and no check-mode
 * group runs under --generate. That is the whole argument, and it is
 * checkable by reading the call sites.
 *
 * The constant is 0x03 - R0433's rendering R-11 applied: "quiescent"
 * is the honest reading for an engine with no gate, since such an
 * engine always ran the arcs a quiescent engine would skip. It is never
 * asserted on.
 */
static uint8_t quiet_mask(const am_chipset_t *c)
{
#if defined(AM_R0434_PREGATE)
    (void)c;
    return (uint8_t)QUIET_BOTH;
#else
    return c->ser_quiet;
#endif
}

static int mask_bit(const am_chipset_t *c, uint8_t bit)
{
    return (quiet_mask(c) & bit) != 0u;
}

/*
 * The other half of the same argument: G2 has to prove that RESET
 * writes the flag, not merely that the flag happens to be right, so it
 * poisons the field first. That is the only WRITE this suite makes to
 * machine state outside the public entry points, it is confined to
 * G2, and it is compiled out of the pre-gate build for the same reason
 * quiet_mask is - the field does not exist there.
 */
static void poison_mask(am_chipset_t *c)
{
#if defined(AM_R0434_PREGATE)
    (void)c;
#else
    c->ser_quiet = 0u;
#endif
}

/* ------------------------------------------------------------------ *
 * THE RECORD (ADR-0043 D4's fixed field order).
 *
 *   cck
 *   ser_per ser_dat ser_tsr ser_tx_cnt ser_rsr ser_rx_cnt ser_rx_nbits
 *   ser_datr ser_rxd ser_rx_prev ser_ovrun        (ADR-0032 D1's order)
 *   intreq & $0801   txd   ipl
 *
 * Lower-case hex, single spaces, no padding, no prefix. A non-OK status
 * from am_chipset_ipl is recorded as `ff`, a value a u8 level can never
 * take. The TXD level comes from am_chipset_serial_tx - ADR-0032 D5's
 * observable, sampled once per colour clock AFTER the tick, exactly as
 * that decision's polling contract says a consumer must.
 * ------------------------------------------------------------------ */
#define RECORD_MAX 256

static void format_record(const am_machine_t *m, char *out, size_t n)
{
    const am_chipset_t *c = &m->chipset;
    uint8_t level = 0u;

    if (am_chipset_ipl(c, &level) != AM_OK) {
        level = 0xFFu;
    }
    (void)snprintf(out, n,
                   "%llx %x %x %x %x %x %x %x %x %x %x %x %x %x %x",
                   (unsigned long long)m->timing.cck,
                   (unsigned)c->ser_per,
                   (unsigned)c->ser_dat,
                   (unsigned)c->ser_tsr,
                   (unsigned)c->ser_tx_cnt,
                   (unsigned)c->ser_rsr,
                   (unsigned)c->ser_rx_cnt,
                   (unsigned)c->ser_rx_nbits,
                   (unsigned)c->ser_datr,
                   (unsigned)c->ser_rxd,
                   (unsigned)c->ser_rx_prev,
                   (unsigned)c->ser_ovrun,
                   (unsigned)(c->intreq & (uint16_t)INT_SERMASK),
                   (unsigned)am_chipset_serial_tx(c),
                   (unsigned)level);
}

/* ------------------------------------------------------------------ *
 * THE RECEIVE FEEDER - R0417's own cadence (feed_bits): the pin is set
 * ONCE PER BIT, before the colour clocks that carry it, "which is what
 * a wire does". Nothing here knows anything about the receiver's
 * sampling phase, which is exactly the point (CC-28 is the model's
 * convention, not the feeder's).
 * ------------------------------------------------------------------ */
typedef struct {
    uint32_t start;
    uint32_t interval;
    uint32_t nbits;
    uint8_t  bits[16];
} rx_window_t;

/* start + `data_bits` data LSB-first + one stop - node01A2's frame.
 * `stop` is a parameter because the stop bit is SAMPLED, STORED AND
 * NEVER CHECKED (m-14b). */
static void rx_frame(rx_window_t *w, uint32_t start, uint32_t interval,
                     uint16_t data, unsigned data_bits, unsigned stop)
{
    unsigned i;
    uint32_t n = 0u;

    w->start = start;
    w->interval = interval;
    w->bits[n++] = 0u;
    for (i = 0u; i < data_bits; i++) {
        w->bits[n++] = (uint8_t)((data >> i) & 1u);
    }
    w->bits[n++] = (uint8_t)stop;
    w->nbits = n;
}

static int feed_window(am_machine_t *m, const rx_window_t *w, uint32_t k)
{
    uint32_t off;

    if (k < w->start) {
        return 0;
    }
    off = k - w->start;
    if (off >= w->nbits * w->interval || (off % w->interval) != 0u) {
        return 0;
    }
    (void)am_chipset_serial_rx(&m->chipset, (int)w->bits[off / w->interval]);
    return 1;
}

/* ------------------------------------------------------------------ *
 * THE SCENARIOS (ADR-0043 D4).
 *
 * Each is a deterministic register script on a freshly composed
 * machine. `setup` runs once, before the first colour clock; `script`
 * runs BEFORE the am_bus_elapse of the colour clock it names, and
 * writes through am_chipset_custom_write or calls am_chipset_serial_rx,
 * neither of which costs machine time - the only idiom under which a
 * register can be written, or a pin driven, at an exactly known colour
 * clock. The record is taken AFTER the elapse. `script` returns
 * non-zero on any clock on which it acted.
 *
 * Length bound (D4): two PAL frames of records, 141,648. Every scenario
 * is far inside it; the hundred-frame idle run is sampled once per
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

static rx_window_t g_w1;
static rx_window_t g_w2;
static rx_window_t g_w3;

static void open_pal(am_machine_t *m)
{
    (void)compose_pal(m);
    park_the_copper(m);
}

static void open_ntsc(am_machine_t *m)
{
    (void)compose_ntsc(m);
    park_the_copper(m);
}

static void open_9600(am_machine_t *m)
{
    open_pal(m);
    chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
}

static void open_fast(am_machine_t *m)
{
    open_pal(m);
    chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
}

/* --- 1: g2anchors - R0417 group 2's four anchors, end to end -------- */
static int script_anchors(am_machine_t *m, uint32_t k)
{
    switch (k) {
    case 8u:     chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A); return 1;
    case 4200u:  chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_B); return 1;
    case 8600u:  chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_C); return 1;
    case 13400u: chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_D); return 1;
    default:     return 0;
    }
}

/* --- 2: g2stream - a second word three bit times into the first ----- */
static int script_stream(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    }
    if (k == 3u * BIT_CCK_9600) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_B);
        return 1;
    }
    return 0;
}

/* --- 3: g3uartbrk - R0417 group 3's break, mid-bit-3 to mid-bit-6 --- */
static int script_uartbrk(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    }
    if (k == 2u * BIT_CCK_9600 + 100u) {
        chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_UARTBRK));
        return 1;
    }
    if (k == 5u * BIT_CCK_9600 + 50u) {
        chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)ADK_UARTBRK);
        return 1;
    }
    return 0;
}

/* --- 4: g4rx8 - R0417 group 4: LONG=0, LONG=1, and a 0 stop bit ----- */
static void setup_rx8(am_machine_t *m)
{
    open_fast(m);
    rx_frame(&g_w1, 16u,  RX_INTERVAL, 0x00A5u, 8u, 1u);
    rx_frame(&g_w2, 120u, RX_INTERVAL, 0x0155u, 9u, 1u);
    rx_frame(&g_w3, 232u, RX_INTERVAL, 0x005Au, 8u, 0u);
}

static int script_rx8(am_machine_t *m, uint32_t k)
{
    if (k == 112u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERPER,
                   (uint16_t)(SERPER_LONG | RX_RATE));
        return 1;
    }
    if (k == 224u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
        return 1;
    }
    if (k == 320u) {
        /* the line is released to MARK after the 0 stop bit, so the
         * scenario ends with the pin where a real wire would leave it */
        (void)am_chipset_serial_rx(&m->chipset, 1);
        return 1;
    }
    return feed_window(m, &g_w1, k)
           || feed_window(m, &g_w2, k)
           || feed_window(m, &g_w3, k);
}

/* --- 5: g4rx9600 - the same frame at the manual's own SERPER -------- */
static void setup_rx9600(am_machine_t *m)
{
    open_9600(m);
    rx_frame(&g_w1, 8u, BIT_CCK_9600, 0x003Cu, 8u, 1u);
}

static int script_rx9600(am_machine_t *m, uint32_t k)
{
    return feed_window(m, &g_w1, k);
}

/* --- 6: g5ovrun - R0417 group 5's gap-0 pair ------------------------ */
static void setup_ovrun(am_machine_t *m)
{
    open_fast(m);
    rx_frame(&g_w1, 8u,  RX_INTERVAL, 0x0011u, 8u, 1u);
    rx_frame(&g_w2, 88u, RX_INTERVAL, 0x0022u, 8u, 1u);
}

static int script_ovrun(am_machine_t *m, uint32_t k)
{
    return feed_window(m, &g_w1, k) || feed_window(m, &g_w2, k);
}

/* --- 7: g6ints - R0417 group 6's two interrupts, in the IPL column -- */
static void setup_ints(am_machine_t *m)
{
    open_fast(m);
    chip_write(m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_TBE | INT_RBF));
    rx_frame(&g_w1, 300u, RX_INTERVAL, 0x0077u, 8u, 1u);
}

static int script_ints(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    }
    if (k == 200u) {
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
        return 1;
    }
    if (k == 500u) {
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_RBF);
        return 1;
    }
    return feed_window(m, &g_w1, k);
}

/* --- 8/9: g7pal, g7ntsc - R0417 group 7's timing pair --------------- */
static void setup_pal9600(am_machine_t *m)
{
    open_9600(m);
}

static void setup_ntsc9600(am_machine_t *m)
{
    open_ntsc(m);
    chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
}

static int script_anchor_c(am_machine_t *m, uint32_t k)
{
    if (k == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_C);
        return 1;
    }
    return 0;
}

/* --- 10: g8break - R0417 group 8's break, looped back through the
 *          seam: 320 seam calls, ONE character, then silence --------- */
static void setup_break_loop(am_machine_t *m)
{
    open_fast(m);
    chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_UARTBRK));
}

static int script_break_loop(am_machine_t *m, uint32_t k)
{
    (void)k;
    /* R0417's own loop clears RBF as soon as a character completes; the
     * clear lands here, before the next tick, which is the same instant
     * as far as any arc is concerned and lets the golden record the
     * completion clock with RBF still set. */
    if ((m->chipset.intreq & (uint16_t)INT_RBF) != 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_RBF);
    }
    (void)am_chipset_serial_rx(&m->chipset, am_chipset_serial_tx(&m->chipset));
    return 1;
}

/* --- 11: g8det - R0417 group 8's determinism run, the seam's heaviest
 *          client: 70,824 seam calls over one PAL frame with every DMA
 *          channel live and a SERDAT write every 2,003 clocks -------- */
static void setup_det(am_machine_t *m)
{
    open_pal(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN | DMACON_DSKEN | 0x000Fu));
    chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
}

static int script_det(am_machine_t *m, uint32_t k)
{
    (void)am_chipset_serial_rx(&m->chipset, (int)((k / 5u) & 1u));
    if ((k % 2003u) == 0u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_C);
    }
    return 1;
}

/* --- 12: idle100 - (i) a hundred idle PAL frames, per line ---------- */

/* --- 13: serdatidle - (ii) idle, then $0000 AT REST, then a second
 *          word before the first finishes ---------------------------- */
static int script_serdatidle(am_machine_t *m, uint32_t k)
{
    switch (k) {
    case 8u:
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    case 4200u:
        /* the value-neutral write: the transmitter is ALREADY at rest,
         * and D2's clear is unconditional anyway */
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, 0x0000u);
        return 1;
    case 4300u:
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    case 4300u + 3u * BIT_CCK_9600:
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_B);
        return 1;
    default:
        return 0;
    }
}

/* --- 14: lastbit - (iii) the final bit interval --------------------- */
static int script_lastbit(am_machine_t *m, uint32_t k)
{
    if (k == 8u) {
        /* the degenerate legal word: two bit times, so the final
         * interval arrives quickly and unambiguously */
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_D);
        return 1;
    }
    return 0;
}

/* --- 15: rxbounce - (iv) RXD 1->0->1 between one pair of ticks ------ */
static int script_rxbounce(am_machine_t *m, uint32_t k)
{
    if (k == 100u || k == 200u || k == 300u) {
        (void)am_chipset_serial_rx(&m->chipset, 0);
        (void)am_chipset_serial_rx(&m->chipset, 1);
        return 1;
    }
    return 0;
}

/* --- 16: breakrx - (v) forty bit times low, then released ----------- */
static int script_breakrx(am_machine_t *m, uint32_t k)
{
    if (k == 50u) {
        (void)am_chipset_serial_rx(&m->chipset, 0);
        return 1;
    }
    if (k == 50u + 40u * RX_INTERVAL) {
        (void)am_chipset_serial_rx(&m->chipset, 1);
        return 1;
    }
    return 0;
}

/* --- 17: peridle - (vi) SERPER and UARTBRK while idle: D2's
 *          "not invalidated" list, driven ---------------------------- */
static int script_peridle(am_machine_t *m, uint32_t k)
{
    switch (k) {
    case 10u:  chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600); return 1;
    case 50u:  chip_write(m, AM_CHIPSET_CUSTOM_ADKCON,
                          (uint16_t)(ADK_SET | ADK_UARTBRK)); return 1;
    case 100u: chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)ADK_UARTBRK); return 1;
    case 150u: chip_write(m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE); return 1;
    case 200u: chip_write(m, AM_CHIPSET_CUSTOM_SERPER,
                          (uint16_t)(SERPER_LONG | RX_RATE)); return 1;
    case 250u: chip_write(m, AM_CHIPSET_CUSTOM_ADKCON,
                          (uint16_t)(ADK_SET | ADK_UARTBRK)); return 1;
    default:   return 0;
    }
}

/* --- 18: txbrk - (vii) a word transmitted under UARTBRK ------------- */
static void setup_txbrk(am_machine_t *m)
{
    open_9600(m);
    chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_UARTBRK));
}

static int script_txbrk(am_machine_t *m, uint32_t k)
{
    if (k == 8u) {
        chip_write(m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
        return 1;
    }
    return 0;
}

static const scenario_t k_scenarios[] = {
    { "g2anchors",  "R0417 group 2 - the four transmit anchors at SERPER 371",
      open_9600,       script_anchors,     16000u, 0 },
    { "g2stream",   "R0417 group 2 - a second word three bit times in: no idle gap",
      open_9600,       script_stream,       8200u, 0 },
    { "g3uartbrk",  "R0417 group 3 - UARTBRK set mid-bit-3, released mid-bit-6",
      open_9600,       script_uartbrk,      4200u, 0 },
    { "g4rx8",      "R0417 group 4 - LONG=0, LONG=1 and a 0 stop bit at RATE 7",
      setup_rx8,       script_rx8,           400u, 0 },
    { "g4rx9600",   "R0417 group 4 - the same frame at SERPER 371",
      setup_rx9600,    script_rx9600,       4200u, 0 },
    { "g5ovrun",    "R0417 group 5 - two characters with gap 0: OVRUN and CC-29",
      setup_ovrun,     script_ovrun,         300u, 0 },
    { "g6ints",     "R0417 group 6 - TBE and RBF through the R0407 backbone",
      setup_ints,      script_ints,          700u, 0 },
    { "g7pal",      "R0417 group 7 - $03AB at SERPER 371 on PAL",
      setup_pal9600,   script_anchor_c,     4464u, 0 },
    { "g7ntsc",     "R0417 group 7 - the same word on NTSC",
      setup_ntsc9600,  script_anchor_c,     4464u, 0 },
    { "g8break",    "R0417 group 8 - the break looped back: one character, then silence",
      setup_break_loop, script_break_loop,    320u, 0 },
    { "g8det",      "R0417 group 8 - one PAL frame, every DMA channel live, 70,824 seam calls",
      setup_det,       script_det,
      (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL, 0 },
    { "idle100",    "(i) a hundred idle PAL frames, sampled per line",
      open_pal,        NULL,
      100u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL, 1 },
    { "serdatidle", "(ii) SERDAT while idle, then $0000 at rest, then a word mid-word",
      open_9600,       script_serdatidle,  12000u, 0 },
    { "lastbit",    "(iii) the final bit interval - 372 clocks at $0001",
      open_9600,       script_lastbit,       900u, 0 },
    { "rxbounce",   "(iv) RXD 1->0->1 by two seam calls between one pair of ticks",
      open_fast,       script_rxbounce,      400u, 0 },
    { "breakrx",    "(v) forty bit times of break, then released: one character",
      open_fast,       script_breakrx,       600u, 0 },
    { "peridle",    "(vi) SERPER and UARTBRK changed while idle - D2's non-invalidations",
      open_pal,        script_peridle,       400u, 0 },
    { "txbrk",      "(vii) a word transmitted under UARTBRK: the shifter runs, the pin is 0",
      setup_txbrk,     script_txbrk,        4200u, 0 }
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
 * The same pass carries the invariant checks: EQUALITY at every
 * post-tick instant (whether or not the record is kept - so the
 * per-line scenario is checked at all 7,082,400 of its colour clocks,
 * not only at its 31,200 records), and SOUNDNESS at the mid-instants
 * after the setup and after every script step. The file header explains
 * why the mid-instants get soundness only.
 * ------------------------------------------------------------------ */
typedef struct {
    uint32_t records;
    uint32_t clocks;
    int golden_ok;
    uint32_t first_diff;            /* record index, or 0xFFFFFFFF */
    char want[RECORD_MAX];
    char got[RECORD_MAX];
    int equal_ok;                   /* bit == definition, post-tick   */
    uint64_t equal_cck;
    uint8_t equal_bit;
    int sound_ok;                   /* bit => definition, mid-instant */
    uint64_t sound_cck;
    uint8_t sound_bit;
    uint32_t mid_instants;
} pass_result_t;

static void trim_newline(char *s)
{
    size_t n = strlen(s);

    while (n > 0u && (s[n - 1u] == '\n' || s[n - 1u] == '\r')) {
        s[--n] = '\0';
    }
}

static void note_equality(pass_result_t *r, const am_machine_t *m)
{
    const am_chipset_t *c = &m->chipset;

    note_terms(c);
    if (mask_bit(c, (uint8_t)QUIET_TX) != oracle_tx_quiet(c)) {
        if (r->equal_ok) {
            r->equal_cck = m->timing.cck;
            r->equal_bit = (uint8_t)QUIET_TX;
        }
        r->equal_ok = 0;
    }
    if (mask_bit(c, (uint8_t)QUIET_RX) != oracle_rx_quiet(c)) {
        if (r->equal_ok) {
            r->equal_cck = m->timing.cck;
            r->equal_bit = (uint8_t)QUIET_RX;
        }
        r->equal_ok = 0;
    }
}

static void note_soundness(pass_result_t *r, const am_machine_t *m)
{
    const am_chipset_t *c = &m->chipset;

    r->mid_instants++;
    if (mask_bit(c, (uint8_t)QUIET_TX) && !oracle_tx_quiet(c)) {
        if (r->sound_ok) {
            r->sound_cck = m->timing.cck;
            r->sound_bit = (uint8_t)QUIET_TX;
        }
        r->sound_ok = 0;
    }
    if (mask_bit(c, (uint8_t)QUIET_RX) && !oracle_rx_quiet(c)) {
        if (r->sound_ok) {
            r->sound_cck = m->timing.cck;
            r->sound_bit = (uint8_t)QUIET_RX;
        }
        r->sound_ok = 0;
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
    r->equal_ok = 1;
    r->sound_ok = 1;
    r->first_diff = 0xFFFFFFFFu;

    sc->setup(&g_m);
    note_soundness(r, &g_m);

    if (out != NULL) {
        (void)fprintf(out, "# serial_state_%s - %s\n", sc->stem, sc->title);
        (void)fprintf(out, "# ADR-0043 D4: cck; ser_per ser_dat ser_tsr ser_tx_cnt "
                           "ser_rsr ser_rx_cnt ser_rx_nbits ser_datr ser_rxd "
                           "ser_rx_prev ser_ovrun; intreq&0801; txd; ipl\n");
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
        if (sc->script != NULL && sc->script(&g_m, k)) {
            note_soundness(r, &g_m);
        }
        if (!elapse1(&g_m)) {
            r->golden_ok = 0;
            return;
        }
        r->clocks++;
        note_equality(r, &g_m);

        if (sc->per_line && g_m.timing.hpos != 0u) {
            continue;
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
    (void)snprintf(buf, n, "%s/serial_state_%s.golden", dir, stem);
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
        printf("  generated %-40s %8u records (%u colour clocks)\n",
               path, (unsigned)r.records, (unsigned)r.clocks);
    }
    return 0;
}

/* ================================================================== *
 * G1 - THE GOLDENS, and the invariant in both directions
 * ================================================================== */
static void test_group1_the_goldens(void)
{
    size_t i;

    printf("test_group1_the_goldens_and_the_invariant\n");

    for (i = 0u; i < SCENARIO_COUNT; i++) {
        char path[512];
        char label[900];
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
                       "*** serial_state_%s reproduces BYTE FOR BYTE the golden the "
                       "PRE-R0434 engine wrote (%s; %u records)",
                       k_scenarios[i].stem, k_scenarios[i].title,
                       (unsigned)r.records);
        CHECK(r.golden_ok, label);
        if (!r.golden_ok && r.first_diff != 0xFFFFFFFFu) {
            printf("         first difference at record %u\n", (unsigned)r.first_diff);
            printf("         golden: %s\n", r.want);
            printf("         replay: %s\n", r.got);
        }

        (void)snprintf(label, sizeof(label),
                       "*** EQUALITY holds at every one of %s's %u post-tick instants: "
                       "each bit EQUALS its ADR-0043 D1 definition (TX: tsr $0001, dat 0, "
                       "tx_cnt 0; RX: rx_cnt 0, rx_prev == rxd)",
                       k_scenarios[i].stem, (unsigned)r.clocks);
        CHECK(r.equal_ok, label);
        if (!r.equal_ok) {
            printf("         first unequal bit: cck %llu, bit %u\n",
                   (unsigned long long)r.equal_cck, (unsigned)r.equal_bit);
        }

        (void)snprintf(label, sizeof(label),
                       "SOUNDNESS holds at %s's %u mid-instants (after the setup and "
                       "after every script step): a SET bit implies its definition",
                       k_scenarios[i].stem, (unsigned)r.mid_instants);
        CHECK(r.sound_ok, label);
        if (!r.sound_ok) {
            printf("         first unsound bit: cck %llu, bit %u\n",
                   (unsigned long long)r.sound_cck, (unsigned)r.sound_bit);
        }
    }
}

/* ================================================================== *
 * G2 - THE RESET VALUE, on BOTH paths and directly (obligation 2)
 * ================================================================== */
static void test_group2_reset(void)
{
    printf("test_group2_reset\n");

    CHECK(compose_pal(&g_m), "a machine composes");
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "*** ser_quiet is 0x03 on a freshly composed machine: am_chipset_init "
          "writes it, because a field whose canonical value is not zero must be set "
          "in BOTH init and reset or a composed machine and a reset one are not the "
          "same machine (R0432's R-7, R0433's R-2, this release's third instance)");
    CHECK(oracle_tx_quiet(&g_m.chipset) && oracle_rx_quiet(&g_m.chipset),
          "and both definitions really do hold there - ADR-0032 D1's reset column: "
          "ser_tsr $0001, ser_dat 0, ser_tx_cnt 0, ser_rx_cnt 0, ser_rxd == "
          "ser_rx_prev == 1 (MARK)");

    /* the direct post-am_chipset_reset instant, no colour clock between */
    poison_mask(&g_m.chipset);
    CHECK(am_chipset_reset(&g_m.chipset) == AM_OK, "am_chipset_reset returns AM_OK");
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "*** and ser_quiet is 0x03 DIRECTLY after am_chipset_reset, with no colour "
          "clock in between - the check the invariant alone can never make, since a "
          "reset that left a bit 0 sets nothing and so can be unsound about nothing; "
          "its only symptom would be a saving that silently is not there");

    /* and the composition path every suite actually uses */
    CHECK(compose_pal(&g_m), "a fresh machine composes");
    poison_mask(&g_m.chipset);
    CHECK(am_machine_reset(&g_m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "*** and 0x03 after am_machine_reset too - whose TWENTY colour clocks (the "
          "reset sequence ends at cck 20) both halves spend quiescent, so the flag "
          "survives them rather than being restored by an arc that happened to run");
    CHECK(g_m.timing.cck == 20u,
          "and the reset really did run its twenty colour clocks - the instant is not "
          "the same one am_chipset_reset gives");
}

/* ================================================================== *
 * G3 - OBLIGATION 4: the last bit interval, EVERY clock of it
 * ================================================================== */
static void test_group3_last_bit_interval(void)
{
    uint32_t k;
    uint32_t interval_clocks = 0u;
    uint32_t bit_set_at = 0u;
    int inside = 0;
    int all_zero = 1;
    int done = 0;
    char label[600];

    printf("test_group3_last_bit_interval\n");

    open_9600(&g_m);
    for (k = 0u; k < 900u && !done; k++) {
        (void)script_lastbit(&g_m, k);
        if (!elapse1(&g_m)) {
            break;
        }
        /*
         * The final bit interval is the state "the shifter has reached
         * its idle posture and the buffer is empty, but the count is
         * still running" - the first two terms true, the third false.
         * The shift that brought ser_tsr to $0001 reloaded the count
         * with ser_bit_interval(), so this lasts a WHOLE bit time.
         */
        if (g_m.chipset.ser_tsr == (uint16_t)TSR_IDLE
                && g_m.chipset.ser_dat == 0u
                && g_m.chipset.ser_tx_cnt != 0u) {
            inside = 1;
            interval_clocks++;
            if (mask_bit(&g_m.chipset, (uint8_t)QUIET_TX)) {
                all_zero = 0;
            }
        } else if (inside) {
            bit_set_at = k;
            done = 1;
        }
    }

    (void)snprintf(label, sizeof(label),
                   "*** the TX bit is 0 on EVERY ONE of the final bit interval's %u "
                   "colour clocks - not one sample at its end. A one-sample form would "
                   "have let the `ser_tx_cnt == 0` term be dropped and still pass, "
                   "because the term only matters DURING the interval (Gate 2 attempt "
                   "1, C-7)", (unsigned)interval_clocks);
    CHECK(inside && all_zero, label);

    (void)snprintf(label, sizeof(label),
                   "*** and the interval is exactly %u colour clocks - node01A1's own "
                   "rule (RATE + 1) at the manual's own 9600-baud SERPER of %u, "
                   "computed here and not imported", (unsigned)BIT_CCK_9600,
                   (unsigned)SERPER_9600);
    CHECK(interval_clocks == BIT_CCK_9600, label);

    CHECK(done && g_m.chipset.ser_tx_cnt == 0u
              && mask_bit(&g_m.chipset, (uint8_t)QUIET_TX),
          "*** and on the very next colour clock the rest arc zeroes the count and the "
          "TX bit is SET - the transmitter is at rest, and from here the whole half is "
          "skipped");
    (void)bit_set_at;
}

/* ================================================================== *
 * G4 - OBLIGATION 5: two seam calls between one pair of ticks
 * ================================================================== */
static void test_group4_seam_between_ticks(void)
{
    uint32_t k;
    int after_low = 1;
    int after_high = 1;
    int after_tick = 1;

    printf("test_group4_seam_between_ticks\n");

    open_fast(&g_m);
    for (k = 0u; k < 60u; k++) {
        (void)elapse1(&g_m);
    }
    CHECK(mask_bit(&g_m.chipset, (uint8_t)QUIET_RX),
          "an undriven receiver is hunting on an unchanged pin, so the RX bit is set");

    (void)am_chipset_serial_rx(&g_m.chipset, 0);
    after_low = !mask_bit(&g_m.chipset, (uint8_t)QUIET_RX);
    CHECK(after_low,
          "*** the FIRST seam call clears the RX bit - and it clears it in the write "
          "itself, before any tick, which is what makes the invalidation complete over "
          "the only writer of ser_rxd outside reset and init");
    CHECK(mask_bit(&g_m.chipset, (uint8_t)QUIET_TX),
          "and it leaves the TX bit alone - two halves, two bits, two clients");

    (void)am_chipset_serial_rx(&g_m.chipset, 1);
    after_high = !mask_bit(&g_m.chipset, (uint8_t)QUIET_RX);
    CHECK(after_high,
          "*** the SECOND seam call, back to MARK in the same inter-tick gap, clears it "
          "again - several calls between two ticks each clear, and the tick then "
          "compares the FINAL level with ser_rx_prev exactly as the ungated model does");

    CHECK(elapse1(&g_m), "one colour clock elapses");
    after_tick = mask_bit(&g_m.chipset, (uint8_t)QUIET_RX);
    CHECK(after_tick,
          "*** and the bit is SET again after that one tick: the arc found prev == rxd "
          "== 1 and re-derived quiescence");
    CHECK(g_m.chipset.ser_rx_cnt == 0u && g_m.chipset.ser_datr == 0u
              && (g_m.chipset.intreq & (uint16_t)INT_RBF) == 0u,
          "*** and NO CHARACTER STARTED - the pin was back at MARK when the tick "
          "sampled it, so there was no 1->0 edge to hunt. The gated and the ungated "
          "model agree because the model hunts EDGES between ticks' samples, not "
          "levels between calls");
}

/* ================================================================== *
 * G5 - OBLIGATION 6: a break longer than a character
 * ================================================================== */
static void test_group5_break(void)
{
    uint32_t k;
    unsigned completions = 0u;
    uint16_t first_word = 0xFFFFu;

    printf("test_group5_break\n");

    open_fast(&g_m);
    for (k = 0u; k < 600u; k++) {
        (void)script_breakrx(&g_m, k);
        if (!elapse1(&g_m)) {
            break;
        }
        if ((g_m.chipset.intreq & (uint16_t)INT_RBF) != 0u) {
            if (completions == 0u) {
                first_word = g_m.chipset.ser_datr;
            }
            completions++;
            chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_RBF);
        }
    }
    CHECK(completions == 1u && first_word == 0x0000u,
          "*** a break of forty bit times yields EXACTLY ONE character ($0000) and then "
          "silence, with the gate in - ADR-0032 D1/D3's B-4 behaviour unchanged. The "
          "receiver is NOT quiescent while the character runs (rx_cnt != 0) and it is "
          "quiescent again afterwards with prev == rxd == 0, which is the case the "
          "`ser_rx_prev == ser_rxd` term exists for: a receiver resting on a LOW pin");
    CHECK(mask_bit(&g_m.chipset, (uint8_t)QUIET_RX),
          "and after the line is released to MARK the RX bit is set again - one tick "
          "after the release, with no edge to hunt");
    CHECK(g_m.chipset.ser_ovrun == 0u,
          "and nothing overran: there was one character, not a stream");
}

/* ================================================================== *
 * G6 - THE STRUCTURAL SITE COUNT over am_chipset.c's own text
 *
 * ADR-0043 D5's pinned constraint. THE FIRST SOURCE-TEXT SITE COUNT
 * INSIDE A C SUITE FOR AN ENGINE FLAG in this project: R0433 pinned the
 * same SHAPE of constraint in a shell structural script (check (15) of
 * check_denise_structure.sh) and R0432 pinned its invalidation
 * behaviourally; the MECHANISM - reading a source file through
 * AM_SOURCE_DIR - is test_cpu_move_matrix.c's. Creating a fourth engine
 * structural script for one flag is new scope (Sec 6.5), so the count
 * lives here, and the behavioural pin (G1) stands beside it.
 * ================================================================== */
#define SITE_MAX 8
#define NAME_MAX 64

typedef struct {
    unsigned clears;
    char clear_fn[SITE_MAX][NAME_MAX];
    int clear_in_serdat_case[SITE_MAX];
    unsigned sets;
    char set_fn[SITE_MAX][NAME_MAX];
    unsigned tx_calls;
    char tx_call_fn[SITE_MAX][NAME_MAX];
    unsigned rx_calls;
    char rx_call_fn[SITE_MAX][NAME_MAX];
    int opened;
} structure_t;

static const char *skip_ws(const char *s)
{
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

/*
 * A function-definition line is one that begins at column 0, is not a
 * preprocessor or comment line, contains '(' and does not end in ';'.
 * All seventy-four such lines in am_chipset.c are function definitions
 * (verified by inspection), and every site this check cares about lives
 * in a function whose signature opens at column 0 on ONE line.
 */
static int function_name_of(const char *line, char *out, size_t n)
{
    const char *paren;
    const char *p;
    size_t len;
    size_t start;
    char trimmed[1024];   /* R0448: sized to the caller's `line[1024]` - the 512 tripped -Wformat-truncation under -Werror at -O2+ */

    if (line[0] == ' ' || line[0] == '\t' || line[0] == '#' || line[0] == '/'
            || line[0] == '*' || line[0] == '}' || line[0] == '\n'
            || line[0] == '\r' || line[0] == '\0') {
        return 0;
    }
    (void)snprintf(trimmed, sizeof(trimmed), "%s", line);
    len = strlen(trimmed);
    while (len > 0u && (trimmed[len - 1u] == '\n' || trimmed[len - 1u] == '\r'
                        || trimmed[len - 1u] == ' ')) {
        trimmed[--len] = '\0';
    }
    if (len == 0u || trimmed[len - 1u] == ';') {
        return 0;
    }
    paren = strchr(trimmed, '(');
    if (paren == NULL) {
        return 0;
    }
    start = (size_t)(paren - trimmed);
    p = trimmed;
    while (start > 0u) {
        char ch = p[start - 1u];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
                || (ch >= '0' && ch <= '9') || ch == '_') {
            start--;
        } else {
            break;
        }
    }
    len = (size_t)(paren - trimmed) - start;
    if (len == 0u || len >= n) {
        return 0;
    }
    memcpy(out, trimmed + start, len);
    out[len] = '\0';
    return 1;
}

static void record_site(char table[SITE_MAX][NAME_MAX], unsigned *count,
                        const char *name)
{
    if (*count < SITE_MAX) {
        (void)snprintf(table[*count], NAME_MAX, "%s", name);
    }
    (*count)++;
}

static void scan_structure(structure_t *s)
{
    FILE *f = fopen(AM_SOURCE_DIR "/src/machine/am_chipset.c", "r");
    char line[1024];
    char current[NAME_MAX];
    int in_serdat_case = 0;

    memset(s, 0, sizeof(*s));
    current[0] = '\0';
    if (f == NULL) {
        return;
    }
    s->opened = 1;
    while (fgets(line, (int)sizeof(line), f) != NULL) {
        const char *t = skip_ws(line);

        if (function_name_of(line, current, sizeof(current))) {
            in_serdat_case = 0;
            continue;
        }
        if (strcmp(current, "am_chipset_custom_write") == 0
                && strncmp(t, "case ", 5) == 0) {
            in_serdat_case =
                (strncmp(t, "case AM_CHIPSET_CUSTOM_SERDAT:", 30) == 0);
        }
        if (t[0] == '*' || (t[0] == '/' && (t[1] == '*' || t[1] == '/'))) {
            continue;                   /* a comment line, not a site */
        }
        if (strstr(line, "chipset->ser_quiet &=") != NULL) {
            record_site(s->clear_fn, &s->clears, current);
            if (s->clears >= 1u && s->clears <= SITE_MAX) {
                s->clear_in_serdat_case[s->clears - 1u] =
                    (strcmp(current, "am_chipset_custom_write") != 0)
                    || in_serdat_case;
            }
        } else if (strstr(line, "chipset->ser_quiet |=") != NULL
                   || strstr(line, "chipset->ser_quiet = ") != NULL) {
            record_site(s->set_fn, &s->sets, current);
        }
        if (line[0] == ' ' || line[0] == '\t') {
            if (strstr(line, "ser_requiet_tx(") != NULL) {
                record_site(s->tx_call_fn, &s->tx_calls, current);
            }
            if (strstr(line, "ser_requiet_rx(") != NULL) {
                record_site(s->rx_call_fn, &s->rx_calls, current);
            }
        }
    }
    (void)fclose(f);
}

static int table_has(char table[SITE_MAX][NAME_MAX], unsigned count,
                     const char *name)
{
    unsigned i;

    for (i = 0u; i < count && i < SITE_MAX; i++) {
        if (strcmp(table[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

static void test_group6_structure(void)
{
    structure_t s;
    char label[700];

    printf("test_group6_structure\n");

    scan_structure(&s);
    CHECK(s.opened,
          "src/machine/am_chipset.c opens through AM_SOURCE_DIR - the "
          "test_cpu_move_matrix mechanism, validation machinery only");
    if (!s.opened) {
        return;
    }

    (void)snprintf(label, sizeof(label),
                   "*** ser_quiet is CLEARED in exactly TWO places (found %u) - "
                   "ADR-0043 D5's pinned constraint, and the first source-text site "
                   "count inside a C suite for an engine flag in this project",
                   s.clears);
    CHECK(s.clears == 2u, label);

    CHECK(s.clears == 2u
              && table_has(s.clear_fn, s.clears, "am_chipset_custom_write")
              && table_has(s.clear_fn, s.clears, "am_chipset_serial_rx"),
          "*** and the two are the SERDAT write case and am_chipset_serial_rx - D2's "
          "invalidation set, which is complete over every writer of every predicate "
          "input outside the arcs, reset and init");

    CHECK(s.clears == 2u && s.clear_in_serdat_case[0] && s.clear_in_serdat_case[1],
          "*** and the one inside am_chipset_custom_write falls between "
          "`case AM_CHIPSET_CUSTOM_SERDAT:` and the next case label - a clear in the "
          "wrong case would satisfy a function-level count and be wrong");

    (void)snprintf(label, sizeof(label),
                   "*** ser_quiet is SET in exactly FOUR places (found %u)", s.sets);
    CHECK(s.sets == 4u, label);

    CHECK(s.sets == 4u
              && table_has(s.set_fn, s.sets, "am_chipset_init")
              && table_has(s.set_fn, s.sets, "am_chipset_reset")
              && table_has(s.set_fn, s.sets, "ser_requiet_tx")
              && table_has(s.set_fn, s.sets, "ser_requiet_rx"),
          "*** and the four are am_chipset_init, am_chipset_reset and the two "
          "re-derivation helpers - the helpers being |=-ONLY is what makes the "
          "\"cleared in exactly two places\" statement true of the source, and it is "
          "sound because each is entered only when its bit is already 0");

    CHECK(s.tx_calls == 1u && table_has(s.tx_call_fn, s.tx_calls, "ser_tick"),
          "*** ser_requiet_tx is called from exactly one place, and that place is "
          "ser_tick - a re-derivation anywhere else would be a second contract about "
          "when the flag is true");
    CHECK(s.rx_calls == 1u && table_has(s.rx_call_fn, s.rx_calls, "ser_tick"),
          "*** and so is ser_requiet_rx");
}

/* ================================================================== *
 * G7 - D2's "NOT INVALIDATED" LIST, driven rather than argued
 * ================================================================== */
static void test_group7_non_invalidations(void)
{
    uint32_t k;
    int stayed = 1;
    int brk_seen = 0;
    int mark_seen = 0;

    printf("test_group7_non_invalidations\n");

    open_pal(&g_m);
    for (k = 0u; k < 400u; k++) {
        (void)script_peridle(&g_m, k);
        if (!elapse1(&g_m)) {
            break;
        }
        if (quiet_mask(&g_m.chipset) != (uint8_t)QUIET_BOTH) {
            stayed = 0;
        }
        if (am_chipset_serial_tx(&g_m.chipset) == 0) {
            brk_seen = 1;
        } else {
            mark_seen = 1;
        }
    }
    CHECK(stayed,
          "*** SERPER written three times and UARTBRK set and cleared, all on an idle "
          "machine, and ser_quiet stays 0x03 throughout: NEITHER PREDICATE READS "
          "ser_per OR adkcon, and the idle arcs consume neither, so neither write "
          "needs an invalidation. The omission is the one D2 has to justify, and this "
          "is it driven rather than argued");
    CHECK(brk_seen && mark_seen,
          "and the run is not vacuous: TXD really did read 0 under the break and 1 "
          "outside it, so the register writes landed - UARTBRK is a mask on the "
          "OBSERVABLE (ADR-0032 D5), which is exactly why the tick never sees it");

    /* INTREQ, the third row of D2's table */
    CHECK(compose_pal(&g_m), "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ,
               (uint16_t)(INT_SETCLR | INT_TBE | INT_RBF));
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "setting INTREQ's TBE and RBF by hand leaves ser_quiet at 0x03 - the arcs "
          "RAISE those bits and never read them, except ser_rx's overrun test, which "
          "runs only inside a character, i.e. with rx_cnt != 0 and the RX bit already "
          "0");
    CHECK(elapse1(&g_m) && quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "and a colour clock later it is still 0x03 - the gate held, and no interrupt "
          "was invented under it");
}

/* ================================================================== *
 * G8 - THE TWO CLEARS, observed directly and in isolation
 * ================================================================== */
static void test_group8_the_two_clears(void)
{
    printf("test_group8_the_two_clears\n");

    CHECK(compose_pal(&g_m), "a machine composes");
    park_the_copper(&g_m);
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH,
          "both halves start quiescent");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, (uint16_t)ANCHOR_A);
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_RX,
          "*** a SERDAT write clears bit 0 and ONLY bit 0, in the write itself - the "
          "transmission starts at the shifter's next boundary inside ser_tick, and "
          "that boundary can only be reached if the half is ungated");
    CHECK(elapse1(&g_m) && g_m.chipset.ser_tsr != (uint16_t)TSR_IDLE
              && (g_m.chipset.intreq & (uint16_t)INT_TBE) != 0u,
          "and one colour clock later the move really happened: the shifter is loaded "
          "and TBE fired");

    CHECK(compose_pal(&g_m), "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, 0x0000u);
    CHECK(quiet_mask(&g_m.chipset) == (uint8_t)QUIET_RX,
          "*** an ALL-ZEROS SERDAT write clears bit 0 too, although it stores nothing "
          "(node01A5, m-13). D2 makes the clear UNCONDITIONAL on purpose: a rule with "
          "no exception is the one a reader can verify, and the cost is one ungated "
          "colour clock in which the arc puts the bit straight back");
    CHECK(oracle_tx_quiet(&g_m.chipset)
              && !mask_bit(&g_m.chipset, (uint8_t)QUIET_TX),
          "*** and THIS IS THE ONE INSTANT AT WHICH THE BIT IS 0 WHILE ITS DEFINITION "
          "IS TRUE - checked here rather than argued, because it is the precision this "
          "release owes D1's sentence \"each equals its definition at every inter-tick "
          "instant\": at POST-TICK instants they are equal (G1 asserts it at 163,808 "
          "of them), and between a value-neutral invalidating write and the next tick "
          "the flag is an OVER-approximation - the safe direction, R0432's own shape. "
          "The unsafe direction is what soundness forbids everywhere");
    CHECK(elapse1(&g_m) && quiet_mask(&g_m.chipset) == (uint8_t)QUIET_BOTH
              && g_m.chipset.ser_tsr == (uint16_t)TSR_IDLE,
          "and one colour clock later the bit is back and nothing was transmitted - "
          "the over-approximation costs a clock and changes no state");

    CHECK(compose_pal(&g_m), "a fresh machine composes");
    park_the_copper(&g_m);
    CHECK(am_chipset_serial_rx(&g_m.chipset, 0) == AM_OK
              && quiet_mask(&g_m.chipset) == (uint8_t)QUIET_TX,
          "*** a seam call clears bit 1 and ONLY bit 1 - the seam is the only writer "
          "of ser_rxd outside reset and init, and the CPU cannot write it (SERDATR's "
          "RXD bit READS it)");
    CHECK(am_chipset_serial_rx(NULL, 1) == AM_ERROR_INVALID_ARGUMENT,
          "and the seam still rejects a NULL chipset rather than crashing - the gate "
          "is added after the guards, not before them");
}

/* ================================================================== *
 * G9 - WHICH TERMS ARE LOAD-BEARING, MEASURED OVER EVERY POST-TICK
 *      INSTANT OF EVERY SCENARIO (163,808 of them plus idle100's
 *      per-clock ones - 7.2 million in all).
 *
 * This group exists because Gate 3's mutation run refused to confirm
 * ADR-0043 D5 obligation 8. Two of its ten mutations - "`ser_dat == 0`
 * dropped" and "`ser_rx_prev == ser_rxd` dropped" - SURVIVED with zero
 * failing checks anywhere, and no scenario could have caught them,
 * because at the instant each flag is re-derived those two terms are
 * IMPLIED by the others:
 *
 *   after ser_tx, `ser_tx_cnt == 0` can only be reached through the
 *   REST branch, whose own guards are `ser_tsr == $0001` and
 *   `ser_dat == 0`; every other exit - the countdown, the shift and the
 *   move - leaves ser_tx_cnt >= 1. So at a re-derivation the count term
 *   implies BOTH others, and this group measures that the OTHER TX
 *   term, `ser_tsr == $0001`, is redundant there as well - which Gate 3
 *   did not expect and obligation 8 does not mention;
 *
 *   after ser_rx, EVERY exit assigns `ser_rx_prev = level`, and level
 *   IS ser_rxd normalised, so ser_rx_prev == ser_rxd always holds
 *   there.
 *
 * Both terms are therefore REDUNDANT DEFENCE - kept under Manifest
 * Sec 7.2 for the reader who does not carry the implication, exactly as
 * ADR-0042 D1 keeps `den_out`. They are redundant BECAUSE the two
 * invalidation sites exist; remove a site as well and the pair is
 * caught at once (the M2+M5 and M3+M6 combinations of the Gate 3
 * notes). What this group does is turn that from an argument into a
 * MEASUREMENT, so that a later release which changes an arc and makes
 * one of them load-bearing finds a red check rather than a silent
 * gain.
 * ================================================================== */
static void test_group9_which_terms_are_load_bearing(void)
{
    char label[700];

    printf("test_group9_which_terms_are_load_bearing\n");

    (void)snprintf(label, sizeof(label),
                   "*** the TX term `ser_tsr == $0001` is REDUNDANT DEFENCE too, and "
                   "THIS ONE GATE 3 DID NOT EXPECT: %llu post-tick instants have it as "
                   "the sole falsifier. Every exit of ser_tx that leaves the shifter "
                   "loaded ALSO reloads ser_tx_cnt, so `ser_tx_cnt == 0` at a "
                   "re-derivation already implies both other terms. Measured, not "
                   "argued - and the reason this group exists at all",
                   (unsigned long long)g_term_witness[TERM_TX_TSR]);
    CHECK(g_term_witness[TERM_TX_TSR] == 0u, label);

    (void)snprintf(label, sizeof(label),
                   "*** the TX term `ser_tx_cnt == 0` IS LOAD-BEARING: %llu instants "
                   "have it as the sole falsifier - the FINAL BIT INTERVAL, 372 colour "
                   "clocks per word at SERPER 371, which is exactly the window Gate 2 "
                   "attempt 1's C-7 sharpened and obligation 4 pins",
                   (unsigned long long)g_term_witness[TERM_TX_CNT]);
    CHECK(g_term_witness[TERM_TX_CNT] > 0u, label);

    (void)snprintf(label, sizeof(label),
                   "*** the RX term `ser_rx_cnt == 0` IS LOAD-BEARING: %llu instants "
                   "have it as the sole falsifier - every colour clock inside a "
                   "character",
                   (unsigned long long)g_term_witness[TERM_RX_CNT]);
    CHECK(g_term_witness[TERM_RX_CNT] > 0u, label);

    (void)snprintf(label, sizeof(label),
                   "*** the TX term `ser_dat == 0` is REDUNDANT DEFENCE, measured: %llu "
                   "instants have it as the sole falsifier, and none is reachable - "
                   "after ser_tx, `tsr == $0001 && tx_cnt == 0` is only reached through "
                   "the rest branch, whose own guard is `ser_dat == 0`. ADR-0043 D5 "
                   "obligation 8 predicts scenario (ii) catches it dropped; Gate 3 "
                   "measured that nothing can, and the term is KEPT under Sec 7.2",
                   (unsigned long long)g_term_witness[TERM_TX_DAT]);
    CHECK(g_term_witness[TERM_TX_DAT] == 0u, label);

    (void)snprintf(label, sizeof(label),
                   "*** the RX term `ser_rx_prev == ser_rxd` is REDUNDANT DEFENCE, "
                   "measured: %llu instants have it as the sole falsifier. Every exit "
                   "of ser_rx assigns ser_rx_prev = level, so it holds at every "
                   "re-derivation. It is what makes ADR-0043's Alternative (C) - "
                   "gating the receiver on rx_cnt ALONE - unsafe only if the SEAM "
                   "CLEAR is also removed, which the M3+M6 combination confirms",
                   (unsigned long long)g_term_witness[TERM_RX_PREV]);
    CHECK(g_term_witness[TERM_RX_PREV] == 0u, label);
}

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "--generate") == 0) {
        printf("=== R0434 serial-state golden generator (ADR-0043 D4) ===\n");
        printf("    eighteen scenarios into %s\n\n", argv[2]);
        return generate_all(argv[2]);
    }
    if (argc > 1) {
        printf("usage: %s [--generate <dir>]\n", argv[0]);
        return 2;
    }

#if defined(AM_R0434_PREGATE)
    /*
     * The pre-gate build exists only to write the goldens from the
     * engine as it stood before the gate. It cannot check anything: the
     * flag it would check does not exist. Refusing is the honest
     * outcome; returning 0 would be a green run that asserted nothing.
     */
    printf("this is the PRE-GATE build (-DAM_R0434_PREGATE): only "
           "--generate <dir> is available\n");
    return 2;
#endif
    printf("=== R0434 Serial quiescence gate - the equivalence, at every colour "
           "clock (ADR-0043) ===\n\n");

    test_group1_the_goldens();
    printf("\n");
    test_group2_reset();
    printf("\n");
    test_group3_last_bit_interval();
    printf("\n");
    test_group4_seam_between_ticks();
    printf("\n");
    test_group5_break();
    printf("\n");
    test_group6_structure();
    printf("\n");
    test_group7_non_invalidations();
    printf("\n");
    test_group8_the_two_clears();
    printf("\n");
    test_group9_which_terms_are_load_bearing();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
