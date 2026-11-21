/*
 * test_serial_uart.c
 *
 * Host-Side Automated Validation for R0417 - Custom Chipset: THE SERIAL
 * UART (ADR-0032 revision 3 + the attempt-3 condition pass, Accepted
 * subject to ratification after THREE Gate 2 attempts - two FAILs and a
 * PASS WITH CONDITIONS). Same tiny, dependency-free [PASS]/[FAIL] style
 * as every other test file here.
 *
 * The NINE groups below are the nine
 * releases/R0417_Serial_UART/docs/serial_uart_design.md Sec 4 names, in
 * its order, and specification S-5
 * (releases/R0417_Serial_UART/specs/serial_uart_implementation.md)
 * makes that list binding.
 *
 * WHAT IS UNDER TEST. Paula's UART is the model's FIRST BIT-SERIAL
 * MACHINERY and its FIRST CHARACTER-STREAM BOUNDARY to the outside
 * world. It has no DMA, no grid slot and no arbiter surface; its clock
 * is the SERPER counter and nothing else. Four genuinely new shapes
 * ride with it, and every assertion below is about one of them:
 *
 *   THE BIT CLOCK            (RATE + 1) colour clocks per bit -
 *                            node01A1's own "the value in this
 *                            register, plus one, is the number of
 *                            color clocks between samples"
 *   THE SHIFT REGISTER AS    TXD is bit 0 of `ser_tsr`; the empty
 *   THE PIN                  posture $0001 is both node01A4's
 *                            "bit-shifted-out position" rule and the
 *                            idle MARK level
 *   THE PIN SEAM             am_chipset_serial_rx / _tx - a LEVEL, not
 *                            an event: the rx entry raises nothing and
 *                            derives nothing (ADR-0032 D3)
 *   THE THREE-SOURCE         SERDATR's live composition, where two of
 *   REGISTER                 the six fields are NOT the mirrors the
 *                            appendix calls them (SRC-8, D4)
 *
 * THE ORACLES, and there are two, neither of them this implementation:
 *
 *   1. THE MANUAL'S OWN WORDS, quoted at the assertion that rests on
 *      them: node01A0 (the UART's advertised range), node01A1 (SERPER
 *      and the N+1 rule, and the 9600-baud figure 371), node01A2 (LONG,
 *      start + 8/9 data + at least one stop), node01A3 (Table 8-9,
 *      SERDATR's six fields, and OVRUN's one-character-time rule),
 *      node01A4 (the transmitter: LSB first, the automatic start bit,
 *      the TSRE position rule, TBE "when SERDAT is free"), node01A5
 *      (the stop bit is part of the written word; an all-zeros write
 *      transmits nothing), node0012 (ADKCON bit 11 UARTBRK "Forces a
 *      UART break (clears TXD) if true"), node003D/node003E (the three
 *      addresses and their fields), node0166 (the SET/CLR protocol).
 *   2. ADR-0032's own decisions D1-D10, which the design's Sec 4 turns
 *      into these nine groups. Where a decision is a CONVENTION (CC-28
 *      the sampling phase, CC-29 the overrun overwrite, the
 *      zero-is-empty labelling) or a RESOLVED SOURCE DIVERGENCE (SRC-8,
 *      SRC-9), the assertion says so in its own message, so the
 *      divergence stays visible in the test output rather than only in
 *      a document.
 *
 * THE FOUR TRANSMIT ANCHORS the design names by value, walked bit by
 * bit here at the manual's own 9600-baud SERPER of 371:
 *
 *      $01AB  10 bit times   the ordinary case
 *      $0100  10 bit times   THE CHARACTER $00 - the case Gate 2's B-2
 *                            found a paraphrase truncating to 2, and
 *                            the reason the idle rule is a POSITION
 *                            rule and never a popcount
 *      $03AB  11 bit times   two stop bits: "any number or combination
 *                            of data and stop bits may be specified"
 *      $0001   2 bit times   the degenerate legal word - a start bit
 *                            and a stop bit, and the proof that the
 *                            terminal check runs BEFORE the shift
 *
 * WHAT IS DELIBERATELY NOT ASSERTED, because it does not exist
 * (ADR-0032 D10): there is NO HOST BRIDGE and NO RS232 LAYER. Nothing
 * here models pinout, handshake lines, buffering or rate adaptation;
 * the seam carries pin LEVELS and nothing else, and byte decode is the
 * tools-side harness's job (Manifest Sec 14.2). The absent-bridge
 * posture is asserted (group 8) precisely because it is the posture
 * this release ships with.
 *
 * THE TWO WRITE PATHS, exactly as R0410's through R0416's suites use
 * them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a transmission can be started at an exactly
 *                  known colour clock. EVERY bit-timing assertion in
 *                  this file needs that precision.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives the THREE
 *                  new addresses' decode with it, in both directions
 *                  and including the byte lanes - among them the exact
 *                  access DiagROM's own polling loop makes.
 *
 * PAL IS THE PROFILE THROUGHOUT except where group 7 says otherwise.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Paula. The one external oracle
 * this release DOES adopt - DiagROM - is a TOOLS-SIDE INSTRUMENT and is
 * deliberately NOT in `verify` (ADR-0032 D8): it is fetched, not
 * committed, so a suite that depended on it would fail on a clean
 * checkout. Group 9 asserts the instrument EXISTS and that the model
 * can execute ROM code as far as a SERDAT write, using a minimal
 * hand-rolled ROM of this file's own - never DiagROM itself.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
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
 * The THREE addresses this release adds (ADR-0032 D6), spelled as
 * literals from node003D's and node003E's own address tables: a test
 * that imports its oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_SERDATR   0x00DFF018u   /* R,  the UART's only readable reg */
#define REG_SERDAT    0x00DFF030u   /* W,  the transmit buffer          */
#define REG_SERPER    0x00DFF032u   /* W,  LONG + RATE                  */

/* The window's neighbours the assertions lean on. */
#define REG_INTREQ    0x00DFF09Cu
#define REG_INTREQR   0x00DFF01Eu
#define REG_INTENA    0x00DFF09Au
#define REG_ADKCON    0x00DFF09Eu
#define REG_ADKCONR   0x00DFF010u
#define REG_DMACON    0x00DFF096u

/* node003E's Table: SERPER bit 15 LONG, bits 14-0 RATE. */
#define SERPER_LONG   0x8000u
/* node01A1's own worked figure: "for 9600 baud ... SERPER = 371". The
 * manual TRUNCATES its own arithmetic here (371.87 exact) and the
 * truncation is recorded, not corrected - the number in the register is
 * the program's, not the model's (ADR-0032 D10). */
#define SERPER_9600   371u
#define BIT_CCK_9600  372u          /* (RATE + 1), node01A1's rule */

/* node01A3's Table 8-9, the six named fields. */
#define DATR_OVRUN    0x8000u
#define DATR_RBF      0x4000u
#define DATR_TBE      0x2000u
#define DATR_TSRE     0x1000u
#define DATR_RXD      0x0800u
#define DATR_DATA     0x03FFu

/* F-SR2/F-SR3: TBE is INTREQ bit 0, RBF bit 11. */
#define INT_TBE       0x0001u
#define INT_RBF       0x0800u
#define INT_SETCLR    0x8000u
#define INT_INTEN     0x4000u
#define INT_DSKSYN    0x1000u

/* node0012's table: UARTBRK is ADKCON bit 11. */
#define ADK_SET       0x8000u
#define ADK_UARTBRK   0x0800u
#define ADK_WORDSYNC  0x0400u

/* F-AG5's Table 7-6, for group 8's all-engines-live frame. */
#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_BPLEN  0x0100u
#define DMACON_COPEN  0x0080u
#define DMACON_SPREN  0x0020u
#define DMACON_DSKEN  0x0010u

#define COPPER_PARK   0x00002800u

/* The four transmit anchors, and the bit counts the design names. */
#define ANCHOR_A      0x01ABu
#define ANCHOR_A_BITS 10u
#define ANCHOR_B      0x0100u
#define ANCHOR_B_BITS 10u
#define ANCHOR_C      0x03ABu
#define ANCHOR_C_BITS 11u
#define ANCHOR_D      0x0001u
#define ANCHOR_D_BITS 2u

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

static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu;
    }
    return value;
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

/* SERDATR through the chipset path: costs no machine time, so it can be
 * sampled once per colour clock inside a trace without moving the beam. */
static uint16_t chip_serdatr(am_machine_t *m)
{
    uint16_t value = 0xEEEEu;

    (void)am_chipset_custom_read(&m->chipset, AM_CHIPSET_CUSTOM_SERDATR, &value);
    return value;
}

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE), the
 * R0411 idiom every chipset suite since has used: a Copper running from
 * PC 0 through whatever chip RAM happens to hold is not this release's
 * subject, and its MOVEs could reach the very registers under test -
 * $030 and $032 are both inside the range a Copper may write without
 * CDANG.
 */
static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/* ------------------------------------------------------------------ *
 * THE TRANSMIT ORACLE - the bit sequence a written word puts on the
 * wire, DERIVED HERE from the manual's own two sentences and never
 * from the implementation:
 *
 *   node01A5  "the stop bit is part of the written word" - so the
 *             word's HIGHEST SET BIT is the stop bit, and it is what
 *             says how long the character is.
 *   node01A4  "a start bit is automatically generated" and the data
 *             is "shifted out least significant bit first".
 *
 * So the wire carries: one 0 (the start bit), then bits 0..S of the
 * word in order, where S is the position of the highest set bit. The
 * four anchors' bit counts fall out of this function rather than being
 * asserted against a table - which is why they are also checked against
 * the design's own numbers below.
 * ------------------------------------------------------------------ */
static unsigned tx_expected_bits(uint16_t word, uint8_t *bits)
{
    unsigned stop = 0u;
    unsigned i;
    unsigned n = 0u;

    if (word == 0u) {
        return 0u;      /* node01A5: nothing will be transmitted */
    }
    for (i = 0u; i < 16u; i++) {
        if (((word >> i) & 1u) != 0u) {
            stop = i;
        }
    }
    bits[n++] = 0u;
    for (i = 0u; i <= stop; i++) {
        bits[n++] = (uint8_t)((word >> i) & 1u);
    }
    return n;
}

/* ------------------------------------------------------------------ *
 * THE PIN TRACE - this suite's one instrument.
 *
 * It advances machine time ONE COLOUR CLOCK AT A TIME and samples the
 * seam exactly as ADR-0032 D5's polling contract says a consumer must:
 * ONCE PER CCK, AFTER the tick. Nothing is instrumented inside the
 * implementation; every recorded value comes from a public entry point.
 * ------------------------------------------------------------------ */
#define TRACE_MAX 8192u
#define BRK_NONE  0xFFFFFFFFu

static uint8_t  g_level[TRACE_MAX];
static uint16_t g_datr[TRACE_MAX];
static uint16_t g_ireq[TRACE_MAX];
/* A SECOND level buffer, so that one trace can be compared against
 * another: group 7 records a PAL run and then a NTSC run, and the two
 * cannot share `g_level`. (Authoring defect found and fixed at Gate 3:
 * the first version stashed the PAL levels in `g_datr`, which the
 * second trace then overwrote - the comparison was against the NTSC
 * run's own data and would have passed whatever the model did.) */
static uint8_t  g_level_ref[TRACE_MAX];

static int trace_tx(am_machine_t *m, unsigned samples,
                    unsigned brk_on, unsigned brk_off)
{
    unsigned i;

    if (samples > TRACE_MAX) {
        return 0;
    }
    for (i = 0u; i < samples; i++) {
        if (i == brk_on) {
            chip_write(m, AM_CHIPSET_CUSTOM_ADKCON,
                       (uint16_t)(ADK_SET | ADK_UARTBRK));
        }
        if (i == brk_off) {
            chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)ADK_UARTBRK);
        }
        if (!elapse(m, 1u)) {
            return 0;
        }
        g_level[i] = (uint8_t)am_chipset_serial_tx(&m->chipset);
        g_datr[i] = chip_serdatr(m);
        g_ireq[i] = m->chipset.intreq;
    }
    return 1;
}

/* ------------------------------------------------------------------ *
 * THE RECEIVE FEEDER - a bit stream presented at the pin at the
 * MODELLED SERPER cadence. The level is set BEFORE the colour clocks
 * that carry the bit, which is what a wire does; nothing here knows
 * anything about the receiver's sampling phase, which is exactly the
 * point (CC-28 is the model's convention, not the feeder's).
 * ------------------------------------------------------------------ */
static int feed_bits(am_machine_t *m, const uint8_t *bits, unsigned n,
                     unsigned interval)
{
    unsigned b;
    unsigned j;

    for (b = 0u; b < n; b++) {
        if (am_chipset_serial_rx(&m->chipset, (int)bits[b]) != AM_OK) {
            return 0;
        }
        for (j = 0u; j < interval; j++) {
            if (!elapse(m, 1u)) {
                return 0;
            }
        }
    }
    return 1;
}

/* start + `data_bits` data LSB-first + one stop, the frame node01A2
 * describes. `stop` is a parameter because the stop bit is SAMPLED,
 * STORED AND NEVER CHECKED (m-14b) and group 4 proves it. */
static unsigned rx_frame(uint16_t data, unsigned data_bits, unsigned stop,
                         uint8_t *bits)
{
    unsigned n = 0u;
    unsigned i;

    bits[n++] = 0u;
    for (i = 0u; i < data_bits; i++) {
        bits[n++] = (uint8_t)((data >> i) & 1u);
    }
    bits[n++] = (uint8_t)stop;
    return n;
}

/* ------------------------------------------------------------------ *
 * THE FOURTEENTH machine_state_equal (ADR-0032's Consequences).
 *
 * Thirteen files already define this helper, and NOT ONE OF THEM NEEDS
 * AN EDIT for this release - which is the whole point of ADR-0032 D1
 * keeping all eleven new fields plain scalars inside am_chipset_t: the
 * struct-wide memcmp below covers every one of them for nothing, and it
 * would have covered none of them had the UART stored a pointer to a
 * host bridge.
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
        return 0;   /* named here for the fourteenth time - the bus is
                     * compared field by field, so a field nobody names
                     * is a field nobody compares (ADR-0025). */
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

/* am_machine_t carries a megabyte of storage, so the suite keeps its
 * instances in static storage rather than on the stack. */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;

/* ================================================================== *
 * GROUP 1 - the registers: the THREE new selects in the ONE decode
 *           table, the two write-only placeholders, SERDATR's live
 *           composition, and DiagROM's own byte-lane poll
 * ================================================================== */
static void test_group1_registers(void)
{
    static const struct { uint16_t offset; uint8_t select; uint8_t cls; const char *name; }
    k_rows[] = {
        { 0x0018u, (uint8_t)AM_CHIPSET_CUSTOM_SERDATR,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ,  "SERDATR" },
        { 0x0030u, (uint8_t)AM_CHIPSET_CUSTOM_SERDAT,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE, "SERDAT"  },
        { 0x0032u, (uint8_t)AM_CHIPSET_CUSTOM_SERPER,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE, "SERPER"  }
    };
    unsigned i;
    int all_rows = 1;
    uint16_t datr;
    uint8_t high;

    printf("test_group1_registers\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);

    for (i = 0u; i < sizeof(k_rows) / sizeof(k_rows[0]); i++) {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;

        if (am_chipset_custom_decode(k_rows[i].offset, &sel, &cls) != AM_OK
                || sel != k_rows[i].select || cls != k_rows[i].cls) {
            all_rows = 0;
        }
    }
    CHECK(all_rows,
          "the THREE new rows are in the ONE decode table with the right select AND "
          "the right class - $018 SERDATR READ, $030 SERDAT WRITE, $032 SERPER WRITE "
          "(node003D/node003E's own direction column)");

    /*
     * THE SELECT SWEEP IS INHERITED, not repeated (ADR-0032 D6): Gate 2
     * executed it with a positive-control-validated probe over all 134
     * binaries and found ZERO existing references to $018, $030 or $032.
     * This assertion records the consequence that matters here - the
     * three offsets were genuinely unclaimed before this release, so
     * these rows change no answer any other suite depends on.
     */
    {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;

        /*
         * R0418, Sec 7.7 AMENDMENT WITH JUSTIFICATION. This assertion
         * used to name $034, "the next even offset up". R0418 claims
         * $034 for POTGO, so the offset changed - but the assertion's
         * POINT did not, and deleting it would have deleted R0417's
         * own evidence that it claimed three registers rather than a
         * range. Re-pointed at $1F8, which node0060's register table
         * never lists (it stops at $1E4 and lists nothing again until
         * $1FE, the Copper NO-OP), so it is RESERVED rather than
         * merely unclaimed - the distinction that matters, because
         * "unclaimed" is exactly what $034 was until R0418 claimed it.
         * Same shape as R0416's own witness move, $DFF008 -> $DFF1F6.
         */
        CHECK(am_chipset_custom_decode(0x01F8u, &sel, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE,
              "and $1F8 - a permanently RESERVED offset - is UNCLAIMED: three "
              "registers were claimed, not a range (H-M2's no-mirrors stance). "
              "$034, this assertion's original offset, is POTGO since R0418");
    }

    /* The two write-only addresses read back the window's placeholder. */
    CHECK(bus_read16(&g_m, REG_SERDAT) == 0x0000u
              && bus_read16(&g_m, REG_SERPER) == 0x0000u,
          "reading the two WRITE-ONLY addresses $DFF030 and $DFF032 gives the "
          "window's placeholder $0000 - the direction column is enforced by the "
          "decode, not by the register");

    /* A write to the read-only address vanishes. */
    datr = bus_read16(&g_m, REG_SERDATR);
    (void)bus_write16(&g_m, REG_SERDATR, 0xFFFFu);
    CHECK(bus_read16(&g_m, REG_SERDATR) == datr,
          "and a WRITE to the read-only $DFF018 changes nothing - a wrong-direction "
          "access falls to the placeholder like any unclaimed offset");

    /* SERPER stores raw, both fields. */
    (void)bus_write16(&g_m, REG_SERPER, (uint16_t)(SERPER_LONG | SERPER_9600));
    CHECK(g_m.chipset.ser_per == (uint16_t)(SERPER_LONG | SERPER_9600),
          "SERPER stores the word RAW - LONG (bit 15) and RATE (bits 14-0) both "
          "kept, and the +1 that turns RATE into a bit interval is applied where "
          "the value is CONSUMED (node003E/node01A1)");

    /*
     * SERDATR AT RESET, field by field - and this is the composition
     * DiagROM meets on its very first instruction.
     */
    (void)bus_write16(&g_m, REG_SERPER, 0x0000u);
    datr = bus_read16(&g_m, REG_SERDATR);
    CHECK(datr == (uint16_t)(DATR_TBE | DATR_TSRE | DATR_RXD),
          "*** SERDATR on a freshly composed machine reads $3800 EXACTLY: TBE=1 "
          "(the LEVEL ser_dat==0, SRC-8), TSRE=1 (the full predicate: the shifter "
          "at $0001 AND the buffer empty), RXD=1 (MARK idle), OVRUN=0, RBF=0, data "
          "0 - the three nonzero resets and nothing else");

    high = bus_read8(&g_m, REG_SERDATR);
    CHECK(high == (uint8_t)(datr >> 8),
          "a BYTE read of $DFF018 returns bits 15-8 - the R0407 lane rule, "
          "unchanged by this release");
    CHECK((high & 0x20u) != 0u,
          "*** and BIT 5 OF THAT BYTE IS TBE - which is DiagROM's ACTUAL polling "
          "loop, `btst #5,$dff018` (earlystart.s:1051/1081, a BYTE operation on an "
          "even address). It reads 1 at reset through SRC-8's resolution; under the "
          "losing appendix reading DumpSerial would time out forty times and latch "
          "its own serial output off (F-SR4)");

    /* The read is PLAIN: reading it twice changes nothing. */
    CHECK(bus_read16(&g_m, REG_SERDATR) == datr
              && bus_read16(&g_m, REG_SERDATR) == datr,
          "SERDATR is a PLAIN read and repeating it changes nothing - node01A3 puts "
          "the clearing in INTREQ (\"you must reset INTF_RBF in INTREQ\"), a "
          "sentence that only makes sense if the read clears nothing (Alternative D "
          "rejected)");
}

/* ================================================================== *
 * GROUP 2 - TRANSMIT END TO END at the manual's own 9600-baud SERPER,
 *           the four anchors walked bit by bit
 * ================================================================== */

/*
 * One anchor, start to finish. Returns 1 if every colour clock of every
 * bit carried the level the manual's rule says it should.
 */
static int walk_anchor(uint16_t word, unsigned expect_bits, const char *name)
{
    uint8_t bits[20];
    unsigned nbits = tx_expected_bits(word, bits);
    unsigned samples = (nbits + 1u) * BIT_CCK_9600;
    unsigned k;
    unsigned j;
    int levels_ok = 1;
    int tsre_ok = 1;
    char message[512];

    if (nbits != expect_bits || samples > TRACE_MAX) {
        printf("  [FAIL] %s: the oracle itself disagrees with the design's bit count\n",
               name);
        g_failures++;
        return 0;
    }
    if (compose(&g_m) != AM_OK) {
        return 0;
    }
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
    if (!elapse(&g_m, 8u)) {            /* a few quiet colour clocks first */
        return 0;
    }
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, word);
    if (!trace_tx(&g_m, samples, BRK_NONE, BRK_NONE)) {
        return 0;
    }

    for (k = 0u; k < nbits; k++) {
        for (j = 0u; j < BIT_CCK_9600; j++) {
            if (g_level[k * BIT_CCK_9600 + j] != bits[k]) {
                levels_ok = 0;
            }
        }
    }
    for (j = nbits * BIT_CCK_9600; j < samples; j++) {
        if (g_level[j] != 1u) {
            levels_ok = 0;         /* the line returns to MARK and stays there */
        }
    }
    /*
     * TSRE, the FULL predicate, CHECK-BEFORE: it is false for every bit
     * up to the last, and true from the moment the LAST bit reaches the
     * pin - because at that moment the shifter holds $0001, "a 1 bit
     * present in the bit-shifted-out position, and the rest of the bits
     * are zeros", and the buffer is empty.
     */
    for (j = 0u; j < (nbits - 1u) * BIT_CCK_9600; j++) {
        if ((g_datr[j] & DATR_TSRE) != 0u) {
            tsre_ok = 0;
        }
    }
    for (j = (nbits - 1u) * BIT_CCK_9600; j < samples; j++) {
        if ((g_datr[j] & DATR_TSRE) == 0u) {
            tsre_ok = 0;
        }
    }

    (void)snprintf(message, sizeof(message),
            "*** $%04X: %u bit times of %u CCK each on TXD, every colour clock of "
            "every bit matching the manual's own rule (start bit, then LSB-first up "
            "to and including the stop bit) - %s",
            (unsigned)word, nbits, (unsigned)BIT_CCK_9600, name);
    CHECK(levels_ok, message);

    (void)snprintf(message, sizeof(message),
            "$%04X: TSRE reads 0 through bits 1-%u and 1 from the last bit onward - "
            "the FULL two-clause predicate, evaluated BEFORE each shift",
            (unsigned)word, nbits - 1u);
    CHECK(tsre_ok, message);

    (void)snprintf(message, sizeof(message),
            "$%04X: TBE (INTREQ bit 0) is set at the FIRST traced colour clock - the "
            "buffer-to-shifter MOVE, which is when \"SERDAT is free\" (node01A4)",
            (unsigned)word);
    CHECK((g_ireq[0] & INT_TBE) != 0u, message);
    return levels_ok && tsre_ok;
}

static void test_group2_transmit(void)
{
    uint16_t datr;
    unsigned i;
    int continuous = 1;
    uint8_t bits_a[20];
    uint8_t bits_b[20];
    unsigned n_a;
    unsigned n_b;

    printf("test_group2_transmit\n");

    (void)walk_anchor(ANCHOR_A, ANCHOR_A_BITS, "the ordinary case");
    (void)walk_anchor(ANCHOR_B, ANCHOR_B_BITS,
                      "THE CHARACTER $00, the case a popcount reading of the idle "
                      "rule truncates to TWO bit times (Gate 2's B-2)");
    (void)walk_anchor(ANCHOR_C, ANCHOR_C_BITS,
                      "TWO STOP BITS: \"any number or combination of data and stop "
                      "bits may be specified\" (node01A4)");
    (void)walk_anchor(ANCHOR_D, ANCHOR_D_BITS,
                      "the degenerate legal word - and the proof that the terminal "
                      "check runs BEFORE the shift, since check-after would never "
                      "terminate on this value");

    /* The buffer level and the interrupt edge are DIFFERENT THINGS. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    datr = chip_serdatr(&g_m);
    CHECK((datr & DATR_TBE) == 0u && (g_m.chipset.intreq & INT_TBE) == 0u,
          "with a word in the buffer and nothing yet moved, SERDATR's TBE reads 0 "
          "AND INTREQ bit 0 is clear - the LEVEL and the EDGE agree while the "
          "buffer is full");
    CHECK(elapse(&g_m, 1u), "one colour clock elapses - the move's boundary");
    datr = chip_serdatr(&g_m);
    CHECK((datr & DATR_TBE) != 0u && (g_m.chipset.intreq & INT_TBE) != 0u,
          "and at the move BOTH become 1: the buffer is free (the level) and the "
          "interrupt fired (the edge)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
    datr = chip_serdatr(&g_m);
    CHECK((g_m.chipset.intreq & INT_TBE) == 0u && (datr & DATR_TBE) != 0u,
          "*** THE DECISIVE SRC-8 OBSERVABLE: clearing INTREQ bit 0 without writing "
          "SERDAT leaves SERDATR's TBE reading 1. Bit 13 is the LEVEL ser_dat==0, "
          "NOT a mirror of the interrupt - chapter 8's reading, which DiagROM's own "
          "polling loop corroborates (F-SR4)");

    /* An all-zeros write starts nothing and raises nothing. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, 0x0000u);
    CHECK(elapse(&g_m, 4u * (uint32_t)BIT_CCK_9600),
          "four bit times elapse after an all-zeros SERDAT write");
    CHECK(g_m.chipset.ser_dat == 0u
              && g_m.chipset.ser_tsr == AM_CHIPSET_SER_TSR_IDLE
              && (g_m.chipset.intreq & INT_TBE) == 0u
              && am_chipset_serial_tx(&g_m.chipset) == 1,
          "*** an ALL-ZEROS SERDAT write starts NOTHING and raises NO TBE EDGE - "
          "node01A5's own sentence (\"if all zeros are written to this register, "
          "nothing will be transmitted\"), and the edge's absence is that "
          "sentence's consequence rather than a second rule (m-13)");

    /* Back-to-back: a write during transmission gives a continuous stream. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
    n_a = tx_expected_bits(ANCHOR_A, bits_a);
    n_b = tx_expected_bits(ANCHOR_B, bits_b);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    /* the second word is written three bit times into the first */
    CHECK(trace_tx(&g_m, 3u * BIT_CCK_9600, BRK_NONE, BRK_NONE),
          "three bit times of the first word are traced");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_B);
    datr = chip_serdatr(&g_m);
    CHECK((datr & DATR_TSRE) == 0u,
          "with a word still shifting AND a word waiting in the buffer, TSRE reads "
          "0 - node01A3's \"after BOTH the word currently in the shift register AND "
          "the word placed into SERDAT have been transmitted\"");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_TBE);
    CHECK(trace_tx(&g_m, (n_a - 3u + n_b) * BIT_CCK_9600, BRK_NONE, BRK_NONE),
          "and the rest of both words is traced");
    for (i = 0u; i < (n_a - 3u); i++) {
        unsigned j;
        for (j = 0u; j < BIT_CCK_9600; j++) {
            if (g_level[i * BIT_CCK_9600 + j] != bits_a[i + 3u]) {
                continuous = 0;
            }
        }
    }
    for (i = 0u; i < n_b; i++) {
        unsigned j;
        for (j = 0u; j < BIT_CCK_9600; j++) {
            if (g_level[(n_a - 3u + i) * BIT_CCK_9600 + j] != bits_b[i]) {
                continuous = 0;
            }
        }
    }
    CHECK(continuous,
          "*** the second word's start bit follows the first word's stop bit with "
          "NO IDLE GAP - a continuous stream, because the move happens at the "
          "boundary where the shifter reaches $0001 and the buffer is not empty");
    CHECK((g_ireq[(n_a - 3u) * BIT_CCK_9600] & INT_TBE) != 0u,
          "and TBE fired again at the SECOND move - one edge per move, which is "
          "what makes a transmit-interrupt-driven driver work");
}

/* ================================================================== *
 * GROUP 3 - UARTBRK: a MASK ON THE PIN, never a stop of the shifter
 * ================================================================== */
static void test_group3_uartbrk(void)
{
    uint8_t bits[20];
    unsigned nbits;
    unsigned samples;
    unsigned brk_on = 2u * BIT_CCK_9600 + 100u;
    unsigned brk_off = 5u * BIT_CCK_9600 + 50u;
    unsigned i;
    int masked_ok = 1;
    int resumed_ok = 1;

    printf("test_group3_uartbrk\n");

    nbits = tx_expected_bits(ANCHOR_A, bits);
    samples = (nbits + 1u) * BIT_CCK_9600;

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    CHECK(trace_tx(&g_m, samples, brk_on, brk_off),
          "a whole $01AB transmission is traced with UARTBRK set part-way through "
          "bit 3 and released part-way through bit 6");

    for (i = brk_on; i < brk_off; i++) {
        if (g_level[i] != 0u) {
            masked_ok = 0;
        }
    }
    CHECK(masked_ok,
          "*** while ADKCON bit 11 is set, TXD reads 0 at every colour clock, "
          "whatever the shifter holds - node0012's \"Forces a UART break (clears "
          "TXD) if true\", rendered as a MASK ON THE PIN");

    for (i = 0u; i < samples; i++) {
        if (i >= brk_on && i < brk_off) {
            continue;
        }
        if (g_level[i] != ((i < nbits * BIT_CCK_9600) ? bits[i / BIT_CCK_9600] : 1u)) {
            resumed_ok = 0;
        }
    }
    CHECK(resumed_ok,
          "*** and OUTSIDE the break every colour clock carries the level the "
          "un-broken transmission would have carried - the shifter NEVER STOPPED, "
          "so releasing the break resumes at the bit the transmitter has reached "
          "rather than at the bit it was interrupted on");

    CHECK(g_m.chipset.ser_tsr == AM_CHIPSET_SER_TSR_IDLE,
          "and the word finished on schedule underneath the break - the shifter is "
          "back at its idle posture $0001");

    /* The bit is ADKCON's, and ADKCON's protocol is SET/CLR. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    (void)bus_write16(&g_m, REG_ADKCON, (uint16_t)(ADK_SET | ADK_UARTBRK));
    CHECK((bus_read16(&g_m, REG_ADKCONR) & ADK_UARTBRK) != 0u
              && am_chipset_serial_tx(&g_m.chipset) == 0,
          "UARTBRK is set through ADKCON's SET/CLR protocol ($8800) and reads back "
          "through ADKCONR - node0012 prints bit 15 with node0166's own words, so "
          "one transcription serves all four registers");
    (void)bus_write16(&g_m, REG_ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    CHECK((bus_read16(&g_m, REG_ADKCONR) & ADK_UARTBRK) != 0u,
          "setting a DIFFERENT ADKCON bit leaves UARTBRK alone - \"bits written "
          "with a zero are always unchanged\", which is what lets the disk's "
          "WORDSYNC and the UART's break share one register");
    (void)bus_write16(&g_m, REG_ADKCON, (uint16_t)ADK_UARTBRK);
    CHECK((bus_read16(&g_m, REG_ADKCONR) & ADK_UARTBRK) == 0u
              && am_chipset_serial_tx(&g_m.chipset) == 1,
          "and clearing it ($0800) returns the pin to the shifter's own level - "
          "MARK, on a transmitter at rest");
    CHECK((bus_read16(&g_m, REG_ADKCONR) & ADK_WORDSYNC) != 0u,
          "with WORDSYNC still set: R0416's bit and R0417's bit are independent "
          "tenants of node0012's register");
}

/* ================================================================== *
 * GROUP 4 - RECEIVE END TO END: SRC-9's per-mode landing, LONG, the
 *           live RXD bit, and the stop bit sampled-stored-never-checked
 * ================================================================== */
#define RX_RATE     7u          /* a short interval keeps the suite quick */
#define RX_INTERVAL 8u          /* (RATE + 1), node01A1's own rule        */

static void test_group4_receive(void)
{
    uint8_t bits[16];
    unsigned n;
    uint16_t datr;

    printf("test_group4_receive\n");

    /* --- LONG = 0: eight data bits, the stop bit at 8 --------------- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    n = rx_frame(0x00A5u, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL),
          "a start bit, eight data bits LSB-first and one stop bit are fed at the "
          "modelled SERPER cadence (node01A2's own frame)");
    CHECK(g_m.chipset.ser_datr == 0x01A5u,
          "*** SRC-9, LONG=0: the byte $A5 lands at bits 7-0 and the STOP BIT AT "
          "BIT 8 - chapter 8's Table 8-9, which won Gate 2 over the appendix's "
          "inverted gloss on three grounds (coherence with its own bit 9; the "
          "appendix contradicting its OWN transmit diagram four lines above; the "
          "appendix's reading giving LONG mode two stop bits and eight data bits)");
    datr = chip_serdatr(&g_m);
    CHECK((datr & 0x0200u) == 0u && (datr & 0x0400u) == 0u,
          "and bits 9 and 10 read 0 - CONVENTIONAL and labelled so (m-14a/m-32): "
          "node01A3 marks bit 10 \"not used at this time\", and in 8-bit mode bit 9 "
          "is simply unoccupied. The window-placeholder precedent, not a Table 8-9 "
          "transcription");
    CHECK((datr & DATR_RBF) != 0u && (g_m.chipset.intreq & INT_RBF) != 0u,
          "RBF (INTREQ bit 11) is raised at the character's completion, and "
          "SERDATR bit 14 mirrors it - the one field both sources agree about");
    CHECK((datr & DATR_OVRUN) == 0u,
          "and OVRUN is clear: one character, nothing overrun");

    /* --- the live RXD bit ------------------------------------------- */
    CHECK(am_chipset_serial_rx(&g_m.chipset, 0) == AM_OK
              && (chip_serdatr(&g_m) & DATR_RXD) == 0u,
          "*** SERDATR bit 11 is the LIVE PIN and can be bit-tested at any instant "
          "- no tick, no character, just the level. This is the observable a "
          "word-granular seam would have erased (F-SR6, Alternative A rejected)");
    CHECK(am_chipset_serial_rx(&g_m.chipset, 1) == AM_OK
              && (chip_serdatr(&g_m) & DATR_RXD) != 0u,
          "and it follows the pin straight back up");
    CHECK(am_chipset_serial_rx(&g_m.chipset, 42) == AM_OK
              && g_m.chipset.ser_rxd == 1u,
          "any NONZERO level stores 1 - a two-level line cannot be handed a third "
          "level (the am_memory_set_overlay convention)");
    CHECK(am_chipset_serial_rx(NULL, 1) == AM_ERROR_INVALID_ARGUMENT,
          "and the seam rejects a NULL chipset rather than crashing");

    /* --- LONG = 1: nine data bits, the stop bit at 9 ----------------- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER,
               (uint16_t)(SERPER_LONG | RX_RATE));
    n = rx_frame(0x0155u, 9u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL),
          "with LONG set, a nine-data-bit frame is fed (node01A2: \"a 1 in this bit "
          "selects 9-bit word receive\")");
    CHECK(g_m.chipset.ser_datr == 0x0355u,
          "*** SRC-9, LONG=1: DB8 takes bit 8 and THE STOP BIT MOVES UP TO 9 - the "
          "stop moves BECAUSE DB8 takes 8, which is the coherence argument that "
          "decided the divergence");

    /* --- the stop bit is sampled, stored, and never checked ---------- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    n = rx_frame(0x005Au, 8u, 0u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL),
          "a frame with a STOP BIT OF 0 - a framing violation on real hardware - is "
          "fed");
    CHECK(g_m.chipset.ser_datr == 0x005Au
              && (g_m.chipset.intreq & INT_RBF) != 0u
              && g_m.chipset.ser_ovrun == 0u,
          "*** the character still COMPLETES, RBF still fires, and bit 8 stores the "
          "0 that arrived: the stop bit is SAMPLED, STORED AND NEVER CHECKED "
          "(m-14b), because SERDATR HAS NO FRAMING ERROR BIT and the register "
          "cannot report what node01A2's \"expects\" invites");

    /* --- the same machine at the manual's own 9600-baud rate --------- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    n = rx_frame(0x003Cu, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, BIT_CCK_9600),
          "and the identical frame is fed at SERPER = 371, 372 colour clocks per "
          "bit");
    CHECK(g_m.chipset.ser_datr == 0x013Cu,
          "landing identically - the receiver's arithmetic is the SERPER counter's "
          "and carries no constant of its own");
}

/* ================================================================== *
 * GROUP 5 - OVRUN: the M-5 inference and CC-29's overwrite, asserted
 *           as decided, with the bit-11-only clear
 * ================================================================== */
static void test_group5_ovrun(void)
{
    uint8_t bits[16];
    unsigned n;

    printf("test_group5_ovrun\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);

    n = rx_frame(0x0011u, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL), "the first character is fed");
    CHECK(g_m.chipset.ser_datr == 0x0111u
              && (g_m.chipset.intreq & INT_RBF) != 0u
              && g_m.chipset.ser_ovrun == 0u,
          "it lands, RBF is pending, and OVRUN is clear");

    /* THE BOUNDARY CASE: gap = 0, the second start bit immediately
     * after the first stop bit. */
    n = rx_frame(0x0022u, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL),
          "and a SECOND character follows with GAP = 0 - its start bit begins on "
          "the colour clock after the first character's stop bit ends, the "
          "back-to-back cadence pinned as the boundary case");
    CHECK(g_m.chipset.ser_ovrun != 0u
              && (chip_serdatr(&g_m) & DATR_OVRUN) != 0u,
          "*** OVRUN sets: a character COMPLETED while INTREQ bit 11 was still "
          "pending. This is the MECHANISM the manual's DURATION describes (\"the "
          "program has one character-receive time to read SERDATR\") and it is "
          "LABELLED AS AN INFERENCE, M-5 - not a separate timer");
    CHECK(g_m.chipset.ser_datr == 0x0122u,
          "*** and CONVENTION CC-29, asserted as decided: the OVERRUN CHARACTER "
          "LOADS SERDATR and the unread one is DESTROYED. \"Another byte of data "
          "was received before the previous byte was picked up\" does not say which "
          "of the two survives; the new word being present is the deterministic "
          "rendering. Trigger: hardware evidence; owner: the milestone release flow");

    /* The bit-11-only clear, negatives first. */
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)INT_RBF);
    CHECK(g_m.chipset.ser_ovrun != 0u,
          "an INTENA write that clears bit 11 does NOT clear OVRUN - it reaches the "
          "same shared SET/CLR tail, and the clear is keyed on the SELECT as well "
          "as the bit (Manifest Sec 16.3, the new coupling named)");
    (void)bus_write16(&g_m, REG_ADKCON, (uint16_t)ADK_UARTBRK);
    CHECK(g_m.chipset.ser_ovrun != 0u,
          "an ADKCON write through the same tail does not clear it either");
    (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)INT_TBE);
    CHECK(g_m.chipset.ser_ovrun != 0u,
          "an INTREQ write that clears bit 0 (TBE) does not clear it - node01A3 "
          "names BIT 11 and no other");
    (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)(INT_SETCLR | INT_RBF));
    CHECK(g_m.chipset.ser_ovrun != 0u,
          "and an INTREQ write that SETS bit 11 does not clear it - F-II2's "
          "protocol: with bit 15 set the write sets bits, and setting RBF is not "
          "resetting it");
    (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)INT_RBF);
    CHECK(g_m.chipset.ser_ovrun == 0u
              && (chip_serdatr(&g_m) & DATR_OVRUN) == 0u,
          "*** an INTREQ write that CLEARS BIT 11 clears OVRUN - node01A3's \"reset "
          "by resetting INTREQ bit 11\", and the only thing in the model that does");
    CHECK(g_m.chipset.ser_datr == 0x0122u,
          "and the received word survives the clear: OVRUN is a latch about "
          "delivery, not about the datum");

    /* With RBF cleared between characters there is no overrun at all. */
    n = rx_frame(0x0033u, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL), "a third character is fed");
    CHECK(g_m.chipset.ser_datr == 0x0133u && g_m.chipset.ser_ovrun == 0u,
          "and with RBF cleared beforehand it lands with NO overrun - which is the "
          "whole of what \"the program has one character-receive time\" buys");
}

/* ================================================================== *
 * GROUP 6 - the two interrupts through the R0407 backbone
 * ================================================================== */
static void test_group6_interrupts(void)
{
    uint8_t bits[16];
    unsigned n;
    uint8_t level = 0xFFu;
    int stayed_clear = 1;
    unsigned i;

    printf("test_group6_interrupts\n");

    /* TBE - level 1. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(INT_SETCLR | INT_INTEN | INT_TBE));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    CHECK(elapse(&g_m, 1u), "one colour clock elapses - the move");
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 1u,
          "*** TBE presents INTERRUPT LEVEL 1 through the R0407 backbone - INTREQ "
          "bit 0 gated by INTENA and derived inside the SAME colour clock the "
          "engine raised it, which is why ser_tick runs before the derive block "
          "(ADR-0032 D6)");

    /* the EDGE, not the level: a full buffer does not re-raise. */
    (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)INT_TBE);
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 0u,
          "clearing INTREQ bit 0 drops the presented level to 0");
    for (i = 0u; i < 8u * BIT_CCK_9600; i++) {
        if (!elapse(&g_m, 1u)) {
            stayed_clear = 0;
            break;
        }
        if ((g_m.chipset.intreq & INT_TBE) != 0u) {
            stayed_clear = 0;
        }
    }
    CHECK(stayed_clear,
          "*** and eight further bit times of shifting raise it NO MORE - TBE is an "
          "EDGE AT THE MOVE, not a level. An empty buffer does not re-raise, which "
          "is exactly why SERDATR carries a level bit of its own");

    /* RBF - level 5. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(INT_SETCLR | INT_INTEN | INT_RBF));
    n = rx_frame(0x0077u, 8u, 1u, bits);
    CHECK(feed_bits(&g_m, bits, n, RX_INTERVAL), "a character is received");
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 5u,
          "*** RBF presents INTERRUPT LEVEL 5 - F-II5's map, and the derivation "
          "happens inside the tick because the SEAM raises nothing (ADR-0032 D3): "
          "am_chipset_serial_rx adds NO derivation point, unlike "
          "am_chipset_disk_input which does");
    CHECK((bus_read16(&g_m, REG_INTREQR) & INT_RBF) != 0u,
          "and INTREQR reads the bit back through the ordinary path");
    (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)INT_RBF);
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 0u,
          "clearing it drops the level - one latch, one clear, ADR-0023's backbone "
          "unchanged by this release");
}

/* ================================================================== *
 * GROUP 7 - timing precision: PAL and NTSC agree exactly, because
 *           machine time is COLOUR-CLOCK denominated
 * ================================================================== */
static void compose_profile(am_machine_t *m, const am_machine_profile_t *profile)
{
    memset(m, 0, sizeof(*m));
    (void)am_machine_init_with_profile(m, profile);
}

static void test_group7_timing(void)
{
    uint8_t bits[20];
    unsigned nbits;
    unsigned samples;
    unsigned i;
    int identical = 1;
    int pal_exact = 1;

    printf("test_group7_timing\n");

    nbits = tx_expected_bits(ANCHOR_C, bits);
    samples = nbits * BIT_CCK_9600;

    compose_profile(&g_a, &am_machine_profile_a500_pal);
    park_the_copper(&g_a);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_C);
    CHECK(trace_tx(&g_a, samples, BRK_NONE, BRK_NONE),
          "a PAL machine transmits $03AB at SERPER = 371");
    for (i = 0u; i < samples; i++) {
        if (g_level[i] != bits[i / BIT_CCK_9600]) {
            pal_exact = 0;
        }
        g_level_ref[i] = g_level[i];        /* keep the PAL trace for the compare */
    }
    CHECK(pal_exact,
          "every bit exactly 372 colour clocks long on PAL");

    compose_profile(&g_b, &am_machine_profile_a500_ntsc);
    park_the_copper(&g_b);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)SERPER_9600);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_C);
    CHECK(trace_tx(&g_b, samples, BRK_NONE, BRK_NONE),
          "and an NTSC machine transmits the same word with the same SERPER");
    for (i = 0u; i < samples; i++) {
        if (g_level[i] != g_level_ref[i]) {
            identical = 0;
        }
    }
    CHECK(identical,
          "*** the two traces are IDENTICAL colour clock for colour clock, across a "
          "word whose eleven bit times span eighteen video lines - and on NTSC both "
          "line lengths, short and long. "
          "The UART's timing is CCK-denominated and consults no video constant - "
          "the two standards differ only in the CCK's REAL DURATION, which is why "
          "the same SERPER gives a different baud rate on the two machines and the "
          "manual prints two formulas (node01A1) for one register");
    CHECK(g_a.timing.vpos != 0u || g_b.timing.vpos != 0u,
          "and the run really did cross line boundaries - it is not vacuous");
}

/* ================================================================== *
 * GROUP 8 - determinism, the reset postures, the absent-bridge posture
 *           and the break that yields ONE character
 * ================================================================== */
static void test_group8_determinism(void)
{
    uint32_t i;
    int stepped = 1;
    unsigned completions = 0u;
    uint16_t first_word = 0xFFFFu;

    printf("test_group8_determinism\n");

    /* --- the reset postures ----------------------------------------- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(g_m.chipset.ser_tsr == AM_CHIPSET_SER_TSR_IDLE
              && g_m.chipset.ser_rxd == 1u
              && g_m.chipset.ser_rx_prev == 1u,
          "*** THREE of the eleven scalars are NONZERO after composition, and all "
          "three are the SOURCES' OWN IDLE PICTURES rather than conventions: the "
          "shifter at Figure 8-12's $0001, and both RXD samples at MARK (the CIA "
          "$FFFF timer latch is the house precedent for a nonzero reset)");
    CHECK(am_machine_reset(&g_m) == AM_OK, "the machine resets");
    CHECK(g_m.chipset.ser_tsr == AM_CHIPSET_SER_TSR_IDLE
              && g_m.chipset.ser_rxd == 1u
              && g_m.chipset.ser_rx_prev == 1u
              && g_m.chipset.ser_per == 0u
              && g_m.chipset.ser_dat == 0u
              && g_m.chipset.ser_tx_cnt == 0u
              && g_m.chipset.ser_rsr == 0u
              && g_m.chipset.ser_rx_cnt == 0u
              && g_m.chipset.ser_datr == 0u
              && g_m.chipset.ser_rx_nbits == 0u
              && g_m.chipset.ser_ovrun == 0u,
          "and RESET reproduces the composition state field by field, all ELEVEN - "
          "am_chipset_reset may not memset the struct (`initialized` has to "
          "survive), so the two functions agreeing is a checked fact and not a "
          "structural one");
    CHECK(chip_serdatr(&g_m) == (uint16_t)(DATR_TBE | DATR_TSRE | DATR_RXD),
          "so a program's first SERDATR read after RESET is answered TSRE=1, TBE=1, "
          "RXD=1 - which is what lets a transmit-ready poll succeed immediately "
          "instead of spinning to a timeout");

    /* --- the absent-bridge posture ---------------------------------- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    CHECK(elapse(&g_m, (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL),
          "a whole PAL frame runs with NOBODY DRIVING THE SERIAL PINS");
    CHECK((chip_serdatr(&g_m) & DATR_RXD) != 0u
              && (g_m.chipset.intreq & INT_RBF) == 0u
              && g_m.chipset.ser_datr == 0u,
          "*** and RXD still reads 1, no character was received and nothing was "
          "invented: with no host bridge the line idles at MARK. That is the "
          "posture this release actually ships with (ADR-0032 D10) - a seam, not a "
          "contract, and the bridge brings its own buffering when it arrives");
    CHECK(am_chipset_serial_tx(NULL) == 1,
          "and a NULL chipset reads MARK too - a defensive read of a line nobody is "
          "driving, never a crash path (am_cia_port_a_pin's own sentence)");

    /* --- the break looped back: ONE character, then silence ---------- */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_UARTBRK));
    for (i = 0u; i < 40u * RX_INTERVAL; i++) {
        (void)am_chipset_serial_rx(&g_m.chipset, am_chipset_serial_tx(&g_m.chipset));
        if (!elapse(&g_m, 1u)) {
            stepped = 0;
            break;
        }
        if ((g_m.chipset.intreq & INT_RBF) != 0u) {
            if (completions == 0u) {
                first_word = g_m.chipset.ser_datr;
            }
            completions++;
            (void)bus_write16(&g_m, REG_INTREQ, (uint16_t)INT_RBF);
        }
    }
    CHECK(stepped, "forty bit times of a UARTBRK break are looped back into RXD");
    CHECK(completions == 1u && first_word == 0x0000u,
          "*** EXACTLY ONE CHARACTER arrives and then the line goes silent - the "
          "behaviour that decided edge-hunting over level-hunting (ADR-0032 D1/D3, "
          "B-4). A level-hunting receiver would have produced a character every ten "
          "bit times for as long as the break was held; the word received is "
          "$0000, stop bit included, because every sample was low");

    /* --- two machines, one frame, every engine live ------------------ */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK,
          "two machines compose");
    park_the_copper(&g_a);
    park_the_copper(&g_b);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN | DMACON_DSKEN | 0x000Fu));
    chip_write(&g_b, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN | DMACON_DSKEN | 0x000Fu));
    chip_write(&g_a, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_SERPER, (uint16_t)RX_RATE);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_A);
    CHECK(machine_state_equal(&g_a, &g_b),
          "and the two start in equal state, serial state included");

    for (i = 0u; i < (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL; i++) {
        int level = (int)((i / 5u) & 1u);

        if (am_chipset_serial_rx(&g_a.chipset, level) != AM_OK
                || am_chipset_serial_rx(&g_b.chipset, level) != AM_OK) {
            stepped = 0;
        }
        if (i % 2003u == 0u) {
            chip_write(&g_a, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_C);
            chip_write(&g_b, AM_CHIPSET_CUSTOM_SERDAT, ANCHOR_C);
        }
        if (!elapse(&g_a, 1u) || !elapse(&g_b, 1u)) {
            stepped = 0;
            break;
        }
    }
    CHECK(stepped,
          "a whole PAL frame runs on both with every DMA channel enabled and the "
          "same serial traffic at the same colour clocks");
    CHECK(g_a.chipset.ser_datr != 0u && (g_a.chipset.intreq & INT_RBF) != 0u,
          "and the UART really did work during it - the run is not vacuous");
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and the two machines are STATE-IDENTICAL afterwards - the memcmp "
          "covers all ELEVEN new serial fields for nothing, which is why ADR-0032 "
          "D1 kept every one of them a scalar and refused to put a host bridge "
          "inside am_chipset_t");
}

/* ================================================================== *
 * GROUP 9 - THE DiagROM INSTRUMENT: it exists, it is tools-side, and
 *           the model can execute ROM code as far as a SERDAT write
 * ================================================================== */

/*
 * A MINIMAL HAND-ROLLED ROM, and DELIBERATELY NOT DiagROM (ADR-0032 D8,
 * specification S-6). DiagROM is fetched and never committed - the
 * conservative license reading, the SingleStepTests precedent - so a
 * suite that loaded it would fail on a clean checkout. What this ROM
 * proves is the one thing the harness needs from the MODEL: that
 * am_memory_load_rom plus a reset really does execute guest code that
 * reaches the UART.
 *
 *   $000  SSP = $00000300
 *   $004  PC  = $00000100
 *   $100  MOVE.W #371,$DFF032     ; SERPER, the manual's 9600 figure
 *   $10A  MOVE.W #$01AB,$DFF030   ; SERDAT, an ordinary character
 *   $114  BRA.S  *                ; and park
 *
 * The overlay maps the ROM at $000000 after reset (ADR-0016 D4), which
 * is why the vectors and the code are addressed low.
 */
#define SMOKE_ROM_SIZE 0x120u
static unsigned char g_smoke_rom[SMOKE_ROM_SIZE];

static void build_smoke_rom(void)
{
    static const unsigned char k_code[] = {
        0x33u, 0xFCu, 0x01u, 0x73u, 0x00u, 0xDFu, 0xF0u, 0x32u,
        0x33u, 0xFCu, 0x01u, 0xABu, 0x00u, 0xDFu, 0xF0u, 0x30u,
        0x60u, 0xFEu
    };

    memset(g_smoke_rom, 0, sizeof(g_smoke_rom));
    g_smoke_rom[0] = 0x00u; g_smoke_rom[1] = 0x00u;
    g_smoke_rom[2] = 0x03u; g_smoke_rom[3] = 0x00u;   /* SSP */
    g_smoke_rom[4] = 0x00u; g_smoke_rom[5] = 0x00u;
    g_smoke_rom[6] = 0x01u; g_smoke_rom[7] = 0x00u;   /* PC  */
    memcpy(&g_smoke_rom[0x100], k_code, sizeof(k_code));
}

static int file_exists(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL) {
        return 0;
    }
    (void)fclose(f);
    return 1;
}

static void test_group9_diagrom_instrument(void)
{
    unsigned steps;
    int reached = 0;

    printf("test_group9_diagrom_instrument\n");

    /*
     * The two tools-side files, at paths CMake bakes in at configure
     * time - the test_mcl68_suite precedent, and the reason this
     * assertion does not depend on the working directory a runner
     * happens to choose.
     */
    CHECK(file_exists(AM_R0417_FETCH_SCRIPT),
          "tools/fetch_diagrom.sh EXISTS - the official binary is FETCHED, NEVER "
          "COMMITTED (ADR-0032 D8, m-10: the conservative license reading and the "
          "SingleStepTests precedent), and the fetch target is gitignored");
    CHECK(file_exists(AM_R0417_HARNESS),
          "tools/run_diagrom.py EXISTS - the harness that loads the binary through "
          "am_memory_load_rom, resets, elapses frames and decodes the TX bit stream "
          "at the MODELLED SERPER rate. It is NOT part of `verify` and never will "
          "be: an instrument run when available, like MCL68's own track");

    build_smoke_rom();
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(am_memory_load_rom(&g_m.memory, g_smoke_rom, (uint32_t)SMOKE_ROM_SIZE)
              == AM_OK,
          "a minimal hand-rolled ROM loads - NOT DiagROM, which runs only through "
          "the tools harness");
    CHECK(am_machine_reset(&g_m) == AM_OK,
          "and the machine resets: the overlay maps the ROM at $000000, so the "
          "reset vectors and the code are read from it");
    park_the_copper(&g_m);

    for (steps = 0u; steps < 64u && !reached; steps++) {
        if (am_machine_step(&g_m) != AM_OK) {
            break;
        }
        if ((g_m.chipset.intreq & INT_TBE) != 0u) {
            reached = 1;
        }
    }
    CHECK(reached,
          "*** and GUEST CODE EXECUTED FROM ROM REACHED THE UART: within a few "
          "instructions the CPU had written SERPER and SERDAT and the engine had "
          "moved the word to the shifter (TBE fired). That is the whole of what the "
          "DiagROM harness needs from the model - am_memory_load_rom, a reset, and "
          "a transmitter that responds to a program");
    CHECK(g_m.chipset.ser_per == (uint16_t)SERPER_9600,
          "the SERPER the ROM wrote is the one the engine is using - 371, the "
          "manual's own 9600-baud figure, and the rate the harness must take from "
          "the MODEL rather than assume (ADR-0032 D5)");
    CHECK(g_m.chipset.ser_tsr != AM_CHIPSET_SER_TSR_IDLE,
          "and the shifter is genuinely busy - a transmission is on the wire, which "
          "is what the harness samples once per colour clock");
}

int main(void)
{
    printf("=== R0417 Serial UART - Paula's UART, the model's first bit-serial "
           "machinery and its first character-stream boundary ===\n\n");

    test_group1_registers();
    printf("\n");
    test_group2_transmit();
    printf("\n");
    test_group3_uartbrk();
    printf("\n");
    test_group4_receive();
    printf("\n");
    test_group5_ovrun();
    printf("\n");
    test_group6_interrupts();
    printf("\n");
    test_group7_timing();
    printf("\n");
    test_group8_determinism();
    printf("\n");
    test_group9_diagrom_instrument();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
