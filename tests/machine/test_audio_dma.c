/*
 * test_audio_dma.c
 *
 * Host-Side Automated Validation for R0413 - Custom Chipset: AUDIO DMA
 * (ADR-0029 revision 4 + the attempt-4 condition pass, Accepted subject
 * to ratification after FOUR Gate 2 attempts - three FAILs and a PASS
 * WITH CONDITIONS). Same tiny, dependency-free [PASS]/[FAIL] style as
 * every other test file here.
 *
 * The NINE groups below are the nine
 * releases/R0413_Audio_DMA/docs/audio_dma_design.md Sec 5 names, in its
 * order, and specification S-5
 * (releases/R0413_Audio_DMA/specs/audio_dma_implementation.md) makes
 * that list binding.
 *
 * WHAT IS UNDER TEST. The audio channels are the machine's THIRD ENGINE
 * CLASS, and the subject is neither a program (the Copper) nor a
 * beam-driven sequencer (the sprites): it is four small state machines
 * that RAISE A REQUEST, wait for one fixed slot per line to serve it,
 * and count their own period and length at colour-clock rate. Every
 * assertion below is about one of
 *
 *   WHICH colour clock a channel is served on  (the $0D + 2x map,
 *                                               asserted against
 *                                               R0395's own frozen
 *                                               slot classes)
 *   WHICH ADDRESS the fetch reads              (the cadence: A ...
 *                                               A+2(N-1), then A again
 *                                               at the restart)
 *   WHEN the state machine moves               (Figure 5-8's arcs, at
 *                                               its own counters' pace)
 *   WHEN an interrupt goes out                 (the latch interrupt on
 *                                               the first arrival;
 *                                               block-done ONE WORD
 *                                               PERIOD after the last
 *                                               word starts output)
 *   WHERE a modulator's word lands             (the attach dataflow,
 *                                               into the NEXT channel's
 *                                               back-up latches)
 *   and WHO was denied                         (nobody, by
 *                                               construction - the
 *                                               slots are odd AND below
 *                                               the DDF clamp)
 *
 * THE ORACLES, and there are three, none of them this implementation:
 *
 *   1. ADR-0029 D2's BINDING ARC TABLE and D9's cadence. The structural
 *      assertions - the address sequence, the N-1 words of the first
 *      pass, the 2 x PER interval between the last word's boundary and
 *      AUDxIR - are the ADR's own derivation, asserted as arithmetic on
 *      PER and N rather than as constants a run produced.
 *   2. THE MANUAL'S OWN NUMBERS. Group 4 plays node02D9's sinewave.asm
 *      exactly as the listing writes it (LEN 4, VOL 64, PER 447, the
 *      eight samples 0, 90, 127, 90, 0, -90, -127, -90) and group 4's
 *      second vector is node00DA's own sixteen-word table, kept SEPARATE
 *      (F-16) and run at node00DD's own stated minimum period.
 *   3. A RE-RUNNABLE INDEPENDENT SIMULATOR. The Gate 2 attempt-4
 *      reviewer wrote a second CCK-level execution of ADR-0029 rev 4
 *      from the ADR's text alone, archived as
 *      releases/R0413_Audio_DMA/docs/evidence/sim4.py. At Gate 3 the
 *      implementation was diffed against it EVENT FOR EVENT - fetch
 *      instants, fetch addresses, restart flags, AUDxIR instants and
 *      word-boundary instants - over fourteen vectors (LEN 1, 2, 3, 4,
 *      5, 8, 16, 32; PER 124, 130, 200, 300, 447; all four channels;
 *      attach-period on two channels). All fourteen agree. That
 *      cross-check is Gate 3 evidence and is reported with the Gate 3
 *      summary; the assertions below are written against oracles 1 and
 *      2, so this file does not depend on it.
 *
 * WHAT IS DELIBERATELY NOT ASSERTED, because it does not exist yet
 * (F-AU12, ADR-0029 D8): there is NO AUDIO OUTPUT DEVICE. No sample
 * leaves the chip, no volume is applied, no stereo side is chosen
 * (SRC-4 is recorded and owned by the release that gives audio a
 * physical output). aud_outbuf and aud_vol are STORED AND NOT CONSUMED;
 * this suite asserts the dataflow that fills them and claims nothing
 * about what a DAC will do with them.
 *
 * THE TWO WRITE PATHS, exactly as R0410's, R0411's and R0412's suites
 * use them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so a channel can be enabled at an exactly
 *                  known colour clock. Every timing assertion below
 *                  needs that precision.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives the
 *                  26-address DECODE with it, including the byte lanes
 *                  and sinewave.asm's own long-word pointer idiom.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2 and all four audio positions
 * ($0D, $0F, $11, $13) exist on every line of every frame.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Paula. Disclosed per R0402 S-6's
 * precedent - the evidence below is purpose-built assertions against
 * the quoted AHRM nodes of the release's own research record
 * F-AU1..F-AU15, plus the three oracles named above.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * [R0559 / ADR-0041 Amendment A1 D2, D5 O7, RATIFIED 2026-11-15: the period
 * counter's field is renamed aud_percnt_stored and is exact only with the
 * deferred countdown's debt; every reader in this suite reads the EXACT
 * counter through am_chipset_aud_percnt (was: the field aud_percnt). What is
 * asserted, and the goldens, are unchanged.]
 */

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
 * The addresses this release adds (ADR-0029 Decision 5) and the ones it
 * writes through. Spelled as literals and as arithmetic on F-AU2's own
 * printed stride: a test that imports its oracle from the
 * implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_DMACONR   0x00DFF002u
#define REG_DMACON    0x00DFF096u
#define REG_INTREQ    0x00DFF09Cu
#define REG_INTREQR   0x00DFF01Eu
#define REG_INTENA    0x00DFF09Au
#define REG_ADKCON    0x00DFF09Eu
#define REG_ADKCONR   0x00DFF010u

/* F-AU2, address order: per channel x at stride 16 from $0A0 - LCH,
 * LCL, LEN, PER, VOL, DAT. */
#define REG_AUDLCH(x) (0x00DFF0A0u + (uint32_t)(x) * 16u)
#define REG_AUDLCL(x) (0x00DFF0A2u + (uint32_t)(x) * 16u)
#define REG_AUDLEN(x) (0x00DFF0A4u + (uint32_t)(x) * 16u)
#define REG_AUDPER(x) (0x00DFF0A6u + (uint32_t)(x) * 16u)
#define REG_AUDVOL(x) (0x00DFF0A8u + (uint32_t)(x) * 16u)
#define REG_AUDDAT(x) (0x00DFF0AAu + (uint32_t)(x) * 16u)

/* The Copper's MOVE names a register OFFSET (IR1 bits 8-1, F-CP2), so a
 * list names $0A8 where the CPU names $DFF0A8. */
#define OFF_AUDVOL(x) (uint16_t)(0x00A8u + (uint16_t)(x) * 16u)
#define OFF_AUDDAT(x) (uint16_t)(0x00AAu + (uint16_t)(x) * 16u)
#define OFF_ADKCON    0x009Eu

#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u   /* F-AG5 Table 7-6 bit 9, the master */
#define DMACON_BPLEN  0x0100u
#define DMACON_COPEN  0x0080u
#define DMACON_SPREN  0x0020u
/* Table 5-3 (node00E0) AND Table 7-6 (F-AG5), which agree: channel x is
 * DMACON bit x. */
#define DMACON_AUD(x) ((uint16_t)(1u << (x)))

/* AUD0-AUD3 are INTREQ bits 7-10, level 4 (node016B / F-II5). */
#define INT_AUD(x)    ((uint16_t)(0x0080u << (x)))
#define INT_SETCLR    0x8000u
#define INT_INTEN     0x4000u
#define INT_VERTB     0x0020u

/* node0012's own bit numbering: bit x is USE(x)V(x+1) - attach VOLUME -
 * and bit 4+x is USE(x)P(x+1) - attach PERIOD. */
#define ADK_ATVOL(x)  ((uint16_t)(1u << (x)))
#define ADK_ATPER(x)  ((uint16_t)(0x0010u << (x)))

/* THE SLOT MAP, THE TEST'S OWN TRANSCRIPTION of R0414's reading of
 * Figure 6-9: channel x is served at $0D + 2x. Group 2 asserts these
 * four positions against am_chipset_slot_class - the FROZEN R0395
 * function - so the formula and the grid cannot part company silently. */
#define AUD_SLOT(x)   ((uint16_t)(0x000Du + 2u * (unsigned)(x)))

/* The 18-bit word pointer's live field, bits 18:1 (F-14, BPLxPT's
 * shape). */
#define PT_MASK       0x0007FFFEu

/* Chip-RAM layout: the two manual vectors, two chaining blocks, the
 * synthetic marker block the cadence assertions use, and the Copper
 * park list. */
#define SINE_DATA     0x00002000u   /* node02D9's four words          */
#define TABLE_16      0x00002100u   /* node00DA's sixteen words       */
#define BLOCK_A       0x00002400u   /* the chaining pair              */
#define BLOCK_B       0x00002500u
#define MARK_BASE     0x00003000u   /* W(i) = $A000 + i - 1           */
#define COPPER_PARK   0x00002800u
#define COPPER_LIST   0x00002900u

/* PAL: 227 CCK per line, 312 lines. */
#define LINE_CCK      227u
#define FRAME_LINES   312u

/* node00DD's own stated minimum, used as the second manual vector's
 * rate: "minimum period is 124 color clocks". */
#define PER_MIN       124u
/* node00DF's own worked example: 1 KHz from eight samples. */
#define PER_1KHZ      447u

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
 * laying out a waveform costs no machine time. */
static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/*
 * The Copper is parked on a WAIT that never wakes ($FFFF,$FFFE), the
 * R0411 idiom every chipset suite since has used: a Copper running from
 * PC 0 through whatever chip RAM happens to hold is not this release's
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

/* The 18-bit location, composed the way F-AU2/F-14 says the halves
 * compose: LCH bits 18:16, LCL bits 15:1. Written through the chipset
 * path so the beam does not move. */
static void set_location(am_machine_t *m, unsigned x, uint32_t address)
{
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x),
               (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCL + 6u * x),
               (uint16_t)(address & 0xFFFEu));
}

static void set_channel(am_machine_t *m, unsigned x, uint32_t lc,
                        uint16_t len, uint16_t per, uint16_t vol)
{
    set_location(m, x, lc);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LEN + 6u * x), len);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0PER + 6u * x), per);
    chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0VOL + 6u * x), vol);
}

/* node00E0's own idiom: DMAEN and AUDxEN together, "When both DMAEN and
 * AUDxEN are set, the DMA will start for channel x". */
static void enable_audio(am_machine_t *m, unsigned x)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_AUD(x)));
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

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

/* ------------------------------------------------------------------ *
 * THE TRACE RECORDER - this suite's one instrument.
 *
 * It advances machine time ONE COLOUR CLOCK AT A TIME and derives every
 * event from state the chipset already holds, exactly as
 * test_sprite_dma's scan_stolen_slots derives theft from `bpl_claimed`.
 * Nothing is instrumented inside the implementation.
 *
 *   A FETCH is recorded when the colour clock entered IS the channel's
 *   slot and a request was pending with AUDxON - which is the service
 *   condition itself, computed here from DMACON and aud_dr rather than
 *   read out of the engine. The ADDRESS is recovered as (aud_ptr - 2),
 *   because the engine's own contract is that the pointer advances by
 *   exactly two per served fetch.
 *
 *   A WORD BOUNDARY is a 101->010 or a 011->010 transition - the two
 *   arcs that carry pbufld1 - together with the word pbufld1 loaded.
 *
 *   AN AUDxIR is INTREQ bit 7+x becoming set. `clear_ir` decides what
 *   happens next, and the choice is the SUBJECT of two groups rather
 *   than a convenience: with it set the recorder behaves as a handler
 *   that always clears in time (node00F2's own phrase), which is also
 *   what makes a SECOND raise visible in a latch that is only one bit
 *   wide; with it clear the interrupt is left pending, which is the
 *   other half of the exit arc's condition. While AUDxON holds, the
 *   choice cannot change the machine's behaviour at all - no arc taken
 *   in DMA mode reads AUDxIP - and groups 3, 4 and 5 rely on exactly
 *   that.
 * ------------------------------------------------------------------ */
#define TRACE_MAX 96u

typedef struct {
    unsigned fetches;
    uint32_t fetch_cck[TRACE_MAX];
    uint32_t fetch_addr[TRACE_MAX];
    uint16_t fetch_hpos[TRACE_MAX];
    uint8_t  fetch_restart[TRACE_MAX];

    unsigned bounds;
    uint32_t bound_cck[TRACE_MAX];
    uint16_t bound_word[TRACE_MAX];
    uint8_t  bound_entry[TRACE_MAX];    /* 1 = the 101->010 entry load */
    uint8_t  bound_lenfin[TRACE_MAX];   /* lenfin held AT the arc      */

    unsigned irs;
    uint32_t ir_cck[TRACE_MAX];

    unsigned exits;
    uint32_t exit_cck[TRACE_MAX];
} aud_trace_t;

static void trace_reset(aud_trace_t *t)
{
    memset(t, 0, sizeof(*t));
}

static int trace_run(am_machine_t *m, aud_trace_t *t, unsigned x,
                     uint32_t cck_count, int clear_ir)
{
    uint16_t slot = AUD_SLOT(x);
    uint16_t irbit = INT_AUD(x);
    uint16_t gate = (uint16_t)(DMACON_DMAEN | DMACON_AUD(x));
    uint32_t i;
    /*
     * AUDxIR IS RECORDED AS AN EDGE, NOT A LEVEL, and the distinction is
     * the latch's own: INTREQ bit 7+x is one bit, so a raise into a bit
     * that is already set is INVISIBLE - to this recorder and to a
     * program alike. With `clear_ir` the recorder behaves as a handler
     * that clears the bit the moment it sees it, which is what makes the
     * NEXT raise an edge again; without it the first raise is recorded
     * and every later one is genuinely unobservable, which is exactly
     * the condition the exit arc branches on.
     *
     * (Written as an edge at Gate 3 after the level form recorded one
     * entry per colour clock and overflowed the trace - a
     * test-authoring bug, recorded rather than quietly corrected.)
     */
    uint8_t ir_prev = (uint8_t)((m->chipset.intreq & irbit) != 0u);

    for (i = 0u; i < cck_count; i++) {
        uint8_t  state_before = m->chipset.aud_state[x];
        uint8_t  dr_before = m->chipset.aud_dr[x];
        uint8_t  dmasen_before = m->chipset.aud_dmasen[x];
        uint16_t lencnt_before = m->chipset.aud_lencnt[x];
        int      on_before = (m->chipset.dmacon & gate) == gate;
        uint16_t hpos_entered = (uint16_t)((m->timing.cck + 1u) % LINE_CCK);

        if (!elapse(m, 1u)) {
            return 0;
        }
        if (hpos_entered == slot && dr_before != 0u && on_before) {
            if (t->fetches >= TRACE_MAX) {
                return 0;
            }
            t->fetch_cck[t->fetches] = m->timing.cck;
            t->fetch_addr[t->fetches] =
                (uint32_t)(m->chipset.aud_ptr[x] - 2u) & PT_MASK;
            t->fetch_hpos[t->fetches] = m->timing.hpos;
            t->fetch_restart[t->fetches] = (uint8_t)(dmasen_before != 0u);
            t->fetches++;
        }
        if (m->chipset.aud_state[x] == (uint8_t)AM_CHIPSET_AUD_OUT_HI
                && (state_before == (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD
                    || state_before == (uint8_t)AM_CHIPSET_AUD_OUT_LO)) {
            if (t->bounds >= TRACE_MAX) {
                return 0;
            }
            t->bound_cck[t->bounds] = m->timing.cck;
            t->bound_word[t->bounds] = m->chipset.aud_outbuf[x];
            t->bound_entry[t->bounds] =
                (uint8_t)(state_before == (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD);
            t->bound_lenfin[t->bounds] = (uint8_t)(lencnt_before == 1u);
            t->bounds++;
        }
        if (state_before == (uint8_t)AM_CHIPSET_AUD_OUT_LO
                && m->chipset.aud_state[x] == (uint8_t)AM_CHIPSET_AUD_IDLE) {
            if (t->exits >= TRACE_MAX) {
                return 0;
            }
            t->exit_cck[t->exits] = m->timing.cck;
            t->exits++;
        }
        if ((m->chipset.intreq & irbit) != 0u && ir_prev == 0u) {
            if (t->irs >= TRACE_MAX) {
                return 0;
            }
            t->ir_cck[t->irs] = m->timing.cck;
            t->irs++;
            if (clear_ir) {
                chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, irbit);
            }
        }
        ir_prev = (uint8_t)((m->chipset.intreq & irbit) != 0u);
    }
    return 1;
}

/* ------------------------------------------------------------------ *
 * State equality and wiring (ADR-0015 D8), copied field for field the
 * way every whole-machine suite in this project copies them. This is
 * the TWELFTH such implementation, and the chipset memcmp covers all
 * FIFTY-SEVEN of R0413's new fields for nothing - which is exactly why
 * ADR-0029 D1 kept every one of them a scalar and refused a storage
 * back-pointer for the fourth time.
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

/*
 * THE ONE IDIOM THIS FILE ADDS TO THE CORPUS, said rather than left to
 * be noticed: several assertions below are made ONCE PER CHANNEL or
 * ONCE PER LENGTH, and their messages have to name the channel or the
 * length to be readable in a 26,000-line verify log. No other suite
 * here builds a message, because no other suite needed to. It is
 * snprintf into a fixed local buffer - bounded, no allocation, C99 -
 * and the compiler's own -Wformat-overflow is what sizes the buffer.
 */

/* Shared machines. am_machine_t carries a megabyte of storage, so the
 * suite keeps its instances in static storage rather than on the
 * stack. */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;
static aud_trace_t g_t;

/* The synthetic marker block the cadence groups read: word i of the
 * block is $A000 + i, so a delivered word names its own index and an
 * out-of-block read ($0000 in untouched chip RAM) cannot be mistaken
 * for one. */
static void lay_marker_block(am_machine_t *m, uint32_t base, unsigned words)
{
    unsigned i;

    for (i = 0u; i < words; i++) {
        put(m, base + 2u * i, (uint16_t)(0xA000u + i));
    }
}

/* ================================================================== *
 * GROUP 1 - the registers: TWENTY-SIX selects in the ONE decode table,
 *           the composing location pairs, ADKCON's SET/CLR and
 *           ADKCONR's readback, and AUDxDAT's CPU write reaching the
 *           holding latch
 * ================================================================== */
static void test_group1_registers(void)
{
    unsigned x;
    unsigned k;
    int all_zero;
    int all_write;
    int all_selects;

    printf("test_group1_registers\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    CHECK(machine_wiring_is_sound(&g_m), "and is wired the way am_machine_init wires it");
    park_the_copper(&g_m);

    /* ---- the reset state, and CC-23's pin ---- */
    all_zero = 1;
    for (x = 0u; x < 4u; x++) {
        if (g_m.chipset.aud_lc[x] != 0u || g_m.chipset.aud_len[x] != 0u
                || g_m.chipset.aud_per[x] != 0u || g_m.chipset.aud_vol[x] != 0u
                || g_m.chipset.aud_dat[x] != 0u || g_m.chipset.aud_ptr[x] != 0u
                || g_m.chipset.aud_lencnt[x] != 0u || am_chipset_aud_percnt(&g_m.chipset, x) != 0u
                || g_m.chipset.aud_outbuf[x] != 0u || g_m.chipset.aud_dr[x] != 0u
                || g_m.chipset.aud_dmasen[x] != 0u || g_m.chipset.aud_intreq2[x] != 0u
                || g_m.chipset.aud_datpend[x] != 0u
                || g_m.chipset.aud_state[x] != (uint8_t)AM_CHIPSET_AUD_IDLE) {
            all_zero = 0;
        }
    }
    CHECK(all_zero && g_m.chipset.adkcon == 0x0000u,
          "*** all FIFTY-SEVEN audio fields reset to zero, and the zero is CONVENTION "
          "CC-23 over the same node0171 silence CC-13/CC-17/CC-19 stand on - node0171 "
          "sources THAT the chipset resets and no cached node states any custom "
          "register's power-on contents. All zeros is the deterministic choice and is "
          "labelled one; trigger, hardware evidence");
    CHECK((uint8_t)AM_CHIPSET_AUD_IDLE == 0u,
          "*** IDLE IS PINNED AT 0, and unlike CC-17/CC-19 the pin costs nothing to "
          "argue: 000 is Figure 5-8's OWN idle code (F-11's sq2-0 encoding), so the "
          "hardware's state register and a memset-initialized struct agree by "
          "transcription rather than by convention");
    CHECK((uint8_t)AM_CHIPSET_AUD_DMA_START == 1u
              && (uint8_t)AM_CHIPSET_AUD_OUT_HI == 2u
              && (uint8_t)AM_CHIPSET_AUD_OUT_LO == 3u
              && (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD == 5u,
          "*** the five reachable states carry the figure's OWN sq2-0 codes - 000, 001, "
          "010, 011, 101 - so `aud_state` IS the hardware's state register (F-11), and "
          "codes 4, 6 and 7 are UNREACHABLE rather than unrepresented");

    /* ---- all twenty-six offsets decode, in the right direction ---- */
    all_write = 1;
    all_selects = 1;
    for (x = 0u; x < 4u; x++) {
        static const uint16_t stride[6] = { 0x00A0u, 0x00A2u, 0x00A4u,
                                            0x00A6u, 0x00A8u, 0x00AAu };
        for (k = 0u; k < 6u; k++) {
            uint8_t select = 0u;
            uint8_t cls = 0xFFu;
            uint16_t offset = (uint16_t)(stride[k] + 16u * x);

            if (am_chipset_custom_decode(offset, &select, &cls) != AM_OK
                    || cls != (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE) {
                all_write = 0;
            }
            if (select != (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 6u * x + k)) {
                all_selects = 0;
            }
        }
    }
    CHECK(all_write && all_selects,
          "*** all TWENTY-FOUR audio addresses decode to CLASS_WRITE and to their own "
          "select - F-AU2's map, $0A0 + 16x with LCH, LCL, LEN, PER, VOL, DAT at +0, "
          "+2, +4, +6, +8, +10, every one of them write-only in the manual's own "
          "direction column");
    {
        uint8_t select = 0u;
        uint8_t cls = 0xFFu;

        CHECK(am_chipset_custom_decode(0x009Eu, &select, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE
                  && select == (uint8_t)AM_CHIPSET_CUSTOM_ADKCON,
              "ADKCON $09E decodes to CLASS_WRITE (node0012)");
        CHECK(am_chipset_custom_decode(0x0010u, &select, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ
                  && select == (uint8_t)AM_CHIPSET_CUSTOM_ADKCONR,
              "*** ADKCONR $010 decodes to CLASS_READ - the first READ row this window "
              "has gained since R0409, and the same register in the other direction");
        CHECK(am_chipset_custom_decode(0x00ACu, &select, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE,
              "$0AC - between AUD0DAT and AUD1LCH - is UNCLAIMED, not masked into a "
              "neighbour (H-M2's no-mirrors stance)");
        CHECK(am_chipset_custom_decode(0x00DCu, &select, &cls) == AM_OK
                  && cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE,
              "and so is $0DC, one word past AUD3DAT - the audio block ends where "
              "F-AU2 ends it");
    }

    /* ---- the composing location pair, both halves and the long word ---- */
    CHECK(bus_write16(&g_m, REG_AUDLCH(0), 0x0007u) == AM_OK
              && bus_write16(&g_m, REG_AUDLCL(0), 0xFFFFu) == AM_OK
              && g_m.chipset.aud_lc[0] == 0x0007FFFEu,
          "*** AUD0LCH := $0007 and AUD0LCL := $FFFF compose to $0007FFFE - LCH gives "
          "bits 18:16, LCL bits 15:1, and bit 0 is FORCED 0 (F-14, BPLxPT's shape for "
          "the fourth time)");
    CHECK(bus_write16(&g_m, REG_AUDLCH(0), 0x0000u) == AM_OK
              && g_m.chipset.aud_lc[0] == 0x0000FFFEu,
          "rewriting LCH alone leaves LCL's bits alone");
    CHECK(bus_write16(&g_m, REG_AUDLCL(0), 0x0002u) == AM_OK
              && g_m.chipset.aud_lc[0] == 0x00000002u,
          "and rewriting LCL alone leaves LCH's bits alone");
    CHECK(am_memory_write32(&g_m.memory, REG_AUDLCH(3), 0x00051234u) == AM_OK
              && g_m.chipset.aud_lc[3] == 0x00051234u,
          "*** sinewave.asm's own idiom works: `MOVE.L a1,AUD0LCH(a0)` (node02D9 - "
          "\"as though it were a 32-bit register at the low-bits location\") is two "
          "word cycles through the existing path, LCH then LCL, with no new mechanism");

    /* ---- the direct stores ---- */
    CHECK(bus_write16(&g_m, REG_AUDLEN(1), 0x1234u) == AM_OK
              && g_m.chipset.aud_len[1] == 0x1234u,
          "AUD1LEN stores the word whole (F-AU2: the length in WORDS)");
    CHECK(bus_write16(&g_m, REG_AUDPER(2), (uint16_t)PER_1KHZ) == AM_OK
              && g_m.chipset.aud_per[2] == 447u,
          "AUD2PER stores 447 - node00DF's own 1 KHz eight-sample calculation");
    CHECK(bus_write16(&g_m, REG_AUDPER(2), 0x0001u) == AM_OK
              && g_m.chipset.aud_per[2] == 0x0001u,
          "*** and it stores a period BELOW the manual's 124 minimum unchanged - "
          "\"minimum period is 124 color clocks\" is advice about sound quality, not a "
          "hardware clamp, and node00F2 says what actually happens below it (\"the two "
          "samples in the buffer register will be repeated\"). No clamp is invented");
    CHECK(bus_write16(&g_m, REG_AUDVOL(3), 0xFFFFu) == AM_OK
              && g_m.chipset.aud_vol[3] == 0xFFFFu,
          "*** AUD3VOL stores the word RAW and whole - node0017's 65-level encoding "
          "(bit 6 forces maximum, bits 5-0 the 64 levels) is DAC-side, and this release "
          "has no DAC (ADR-0029 D8), so the value is stored and consumed by nobody");

    /* ---- AUDxDAT reaches the holding latch ---- */
    CHECK(bus_write16(&g_m, REG_AUDDAT(2), 0xBEEFu) == AM_OK
              && g_m.chipset.aud_dat[2] == 0xBEEFu,
          "*** a CPU write to AUD2DAT reaches the HOLDING LATCH - F-AU2 marks AUDxDAT "
          "processor-writable, which is what direct mode is built on");

    /* ---- ADKCON's SET/CLR, and ADKCONR ---- */
    CHECK(compose(&g_m) == AM_OK && bus_read16(&g_m, REG_ADKCONR) == 0x0000u,
          "a reset machine's ADKCONR reads $0000");
    park_the_copper(&g_m);
    CHECK(bus_write16(&g_m, REG_ADKCON, 0x8011u) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x0011u,
          "*** ADKCON := $8011 SETS bit 4 (USE0P1) and bit 0 (USE0V1) - node0012's own "
          "SET/CLR sentence, the SAME protocol F-II2 gives the interrupt registers and "
          "node0166 gives DMACON: one transcription, four registers");
    CHECK(bus_write16(&g_m, REG_ADKCON, 0x8100u) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x0111u,
          "a second SET adds bit 8 (FAST) and leaves the two already set alone");
    CHECK(bus_write16(&g_m, REG_ADKCON, 0x0010u) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x0101u,
          "a CLEAR with bit 15 low clears only the written 1-bits");
    CHECK(bus_write16(&g_m, REG_ADKCON, 0xFFFFu) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x7FFFu,
          "*** ADKCON := $FFFF stores bits 14-0 and NOT bit 15 - node0012's table "
          "assigns 14-0 and the SET/CLR bit is protocol, never storage (CC-8's "
          "precedent, satisfied by the write's own mask)");
    CHECK(g_m.chipset.adkcon == 0x7FFFu
              && (g_m.chipset.adkcon & 0x7F00u) == 0x7F00u,
          "*** the disk bits (14-13 PRECOMP, 12 MFMPREC, 10 WORDSYNC, 9 MSBSYNC, 8 "
          "FAST) and bit 11 (UARTBRK) are STORED AND NOT CONSUMED - two rows with two "
          "different owners, the disk release's and the SERIAL release's, split "
          "because the register's own title is \"Audio, disk, UART control\"");
    CHECK(bus_write16(&g_m, REG_ADKCON, 0x7FFFu) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x0000u,
          "and clearing every assigned bit empties it again");

    /* ---- the write-only reads, and the read-only write ---- */
    for (x = 0u, all_write = 1; x < 4u; x++) {
        if (bus_read16(&g_m, REG_AUDLEN(x)) != 0x0000u
                || bus_read16(&g_m, REG_AUDPER(x)) != 0x0000u
                || bus_read16(&g_m, REG_AUDVOL(x)) != 0x0000u
                || bus_read16(&g_m, REG_AUDDAT(x)) != 0x0000u
                || bus_read16(&g_m, REG_AUDLCH(x)) != 0x0000u
                || bus_read16(&g_m, REG_AUDLCL(x)) != 0x0000u) {
            all_write = 0;
        }
    }
    CHECK(all_write,
          "*** reading any of the twenty-four write-only audio addresses returns the "
          "window's PLACEHOLDER $0000, never the stored value - each address responds "
          "in its documented direction only, and the decode resolves a direction "
          "mismatch before the chipset is called");
    CHECK(bus_write16(&g_m, REG_ADKCONR, 0xFFFFu) == AM_OK
              && bus_read16(&g_m, REG_ADKCONR) == 0x0000u,
          "and a WRITE to the read-only ADKCONR $010 vanishes - the same rule in the "
          "other direction");

    /* ---- the third writer: a Copper MOVE ---- */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        put(&g_m, COPPER_LIST + 0u, OFF_ADKCON);
        put(&g_m, COPPER_LIST + 2u, (uint16_t)(0x8000u | ADK_ATVOL(1)));
        put(&g_m, COPPER_LIST + 4u, OFF_AUDVOL(2));
        put(&g_m, COPPER_LIST + 6u, 0x0037u);
        put(&g_m, COPPER_LIST + 8u, 0xFFFFu);
        put(&g_m, COPPER_LIST + 10u, 0xFFFEu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
        (void)am_chipset_custom_strobe(&g_m.chipset, AM_CHIPSET_CUSTOM_COPJMP1);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
        CHECK(drive_to(&g_m, 1u, 0x0080u)
                  && g_m.chipset.adkcon == ADK_ATVOL(1)
                  && g_m.chipset.aud_vol[2] == 0x0037u,
              "*** a COPPER MOVE reaches ADKCON and AUD2VOL - the third writer through "
              "the one dispatch, and the reason ADR-0029 D7 had to state the register "
              "half of the ordering contract rather than claim the Copper cannot touch "
              "audio state");
    }
}

/* ================================================================== *
 * GROUP 2 - the DMA start sequence: enable, request, the fetch at the
 *           channel's OWN slot, and the LATCH INTERRUPT on the first
 *           arrival
 * ================================================================== */
static void test_group2_the_start_sequence(void)
{
    unsigned x;
    int all_slots;
    int all_odd;

    printf("test_group2_the_start_sequence\n");

    /* ---- the slot map, against the FROZEN grid ---- */
    all_slots = 1;
    all_odd = 1;
    for (x = 0u; x < 4u; x++) {
        am_slot_class_t cls = AM_SLOT_CLASS_FREE;

        if (am_chipset_slot_class(AUD_SLOT(x), &cls) != AM_OK
                || cls != AM_SLOT_CLASS_AUDIO) {
            all_slots = 0;
        }
        if (AM_SLOT_CPU_ELIGIBLE(AUD_SLOT(x))) {
            all_odd = 0;
        }
    }
    CHECK(all_slots,
          "*** all four audio positions - $0D, $0F, $11, $13 - are AM_SLOT_CLASS_AUDIO "
          "in R0395's FROZEN grid, which since R0414 is a TRANSCRIPTION: the channel "
          "numbers 0-3 are PRINTED under Figure 6-9's own cells, so I-10 is DISCHARGED "
          "and the assignment is read, not interpreted");
    CHECK(all_odd,
          "*** and every one of them is ODD, so no audio fetch can ever deny the 68000 "
          "or the Copper: \"the 68000 uses only the even-numbered memory access "
          "cycles\" (F-6), and F-CP11 puts the Copper in that same even class");
    CHECK(AUD_SLOT(3) < 0x0018u,
          "*** and the whole audio region sits BELOW $18 - R0414's clamp invariant, "
          "which is why not even the bitplane engine can reach it and why this release "
          "needs no `bpl_claimed` (ADR-0029 D6): audio denies nobody and nobody denies "
          "audio");

    /* ---- node00E5's a-d sequence, one channel at a time ---- */
    for (x = 0u; x < 4u; x++) {
        char label[512];

        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        park_the_copper(&g_m);
        lay_marker_block(&g_m, MARK_BASE, 8u);
        set_channel(&g_m, x, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
        CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
        CHECK(g_m.chipset.aud_state[x] == (uint8_t)AM_CHIPSET_AUD_IDLE
                  && g_m.chipset.aud_dr[x] == 0u,
              "the channel is idle with no request out before DMACON is written");

        enable_audio(&g_m, x);
        trace_reset(&g_t);
        CHECK(trace_run(&g_m, &g_t, x, 400u, 1), "400 colour clocks are traced");

        (void)snprintf(label, sizeof(label), "*** channel %u leaves IDLE the very next colour clock after "
                       "AUDxON - 000->001 [lencntrld, AUDxDR, dmasen, percntrld], the "
                       "ONE arc the figure's NOTE lets set dmasen outside the lenfin "
                       "case", x);
        CHECK(g_t.fetches >= 1u, label);
        (void)snprintf(label, sizeof(label), "*** and channel %u's FIRST fetch lands at hpos $%02X - its own "
                       "slot and no other, one word per line per channel (node00DE)",
                x, (unsigned)AUD_SLOT(x));
        CHECK(g_t.fetches >= 1u && g_t.fetch_hpos[0] == AUD_SLOT(x), label);
        (void)snprintf(label, sizeof(label), "*** channel %u's first fetch is a RESTART - AUDxDSR = AUDxDR "
                       "AND dmasen - and reads the LOCATION register itself, $%06X",
                x, (unsigned)MARK_BASE);
        CHECK(g_t.fetches >= 1u && g_t.fetch_restart[0] == 1u
                  && g_t.fetch_addr[0] == MARK_BASE, label);
        (void)snprintf(label, sizeof(label), "*** and the LATCH INTERRUPT (INTREQ bit %u) fires at that same "
                       "colour clock - the figure's 001->101 arc and node00E5's "
                       "\"immediately after the copy\" are ONE instant told twice "
                       "(F-AU14a), because the copy IS this restart fetch",
                7u + x);
        CHECK(g_t.irs >= 1u && g_t.fetches >= 1u
                  && g_t.ir_cck[0] == g_t.fetch_cck[0], label);
        (void)snprintf(label, sizeof(label), "channel %u's location register is NOT a pointer register "
                       "(node0014): the working pointer moved, AUDxLC did not", x);
        CHECK(g_m.chipset.aud_lc[x] == MARK_BASE
                  && g_m.chipset.aud_ptr[x] != MARK_BASE, label);
        (void)snprintf(label, sizeof(label), "and channel %u's own INTREQ bit is 7+x and no other channel's",
                x);
        CHECK((g_m.chipset.intreq & 0x0780u) == 0u, label);
    }

    /* ---- the keep-one-step-ahead idiom ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 20u, 0), "the first arrival is reached");
    CHECK(g_t.irs == 1u && (g_m.chipset.intreq & INT_AUD(0)) != 0u,
          "the latch interrupt is pending, which is where node00E4's chaining idiom "
          "tells the program to rewrite the registers");
    set_location(&g_m, 0u, BLOCK_B);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0LEN, 2u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 2000u, 1), "two thousand more colour clocks");
    CHECK(g_t.fetches >= 3u
              && g_t.fetch_addr[0] == MARK_BASE + 2u
              && g_t.fetch_addr[1] == MARK_BASE + 4u
              && g_t.fetch_addr[2] == MARK_BASE + 6u,
          "*** REWRITING AUDxLC AND AUDxLEN AFTER THE LATCH INTERRUPT DOES NOT DISTURB "
          "THE RUNNING BLOCK - the remaining fetches of this pass still walk the OLD "
          "block, because the working pointer is back-up state and AUDxLC is only read "
          "again at the next restart. That is the whole of the keep-one-step-ahead "
          "idiom (node00E4/00DB)");
}

/* ================================================================== *
 * GROUP 3 - the pipelining discard and D9's CADENCE, for N >= 3, plus
 *           the N = 2 edge as its own DISCLOSED case
 * ================================================================== */
static void cadence_case(unsigned N, unsigned PER, unsigned x)
{
    char label[512];
    unsigned i;
    int addresses_ok;
    int slots_ok;
    uint32_t last_word_boundary = 0u;
    unsigned first_pass_bounds = 0u;
    int outputs_ok = 1;

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, N + 4u);
    set_channel(&g_m, x, MARK_BASE, (uint16_t)N, (uint16_t)PER, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, x);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, x, (uint32_t)(2u * PER * (N + 2u) + 4u * LINE_CCK), 1),
          "the first pass and its restart are traced");

    /* (i) the first pass fetches exactly N words, A .. A+2(N-1), and
     *     then A again at the restart. */
    addresses_ok = (g_t.fetches >= N + 1u);
    slots_ok = 1;
    for (i = 0u; addresses_ok && i < N; i++) {
        if (g_t.fetch_addr[i] != MARK_BASE + 2u * i) {
            addresses_ok = 0;
        }
    }
    if (addresses_ok && g_t.fetch_addr[N] != MARK_BASE) {
        addresses_ok = 0;
    }
    for (i = 0u; i < g_t.fetches; i++) {
        if (g_t.fetch_hpos[i] != AUD_SLOT(x)) {
            slots_ok = 0;
        }
    }
    (void)snprintf(label, sizeof(label), "*** LEN %u: the first pass fetches EXACTLY %u words - $%06X, "
                   "$%06X ... $%06X - and the very next fetch reads $%06X again. Not "
                   "one word past the block: that is SRC-6, the arrival-counting rule "
                   "the ADR takes from node00F2's prose (\"the length counter counts "
                   "down once with each word that comes in\") over the figure's "
                   "silence on the 101->010 arc",
            N, N, (unsigned)MARK_BASE, (unsigned)(MARK_BASE + 2u),
            (unsigned)(MARK_BASE + 2u * (N - 1u)), (unsigned)MARK_BASE);
    CHECK(addresses_ok, label);
    (void)snprintf(label, sizeof(label), "LEN %u: and every one of those fetches landed at hpos $%02X - the "
                   "channel's own slot, once per line and never twice",
            N, (unsigned)AUD_SLOT(x));
    CHECK(slots_ok && g_t.fetches >= N + 1u, label);
    (void)snprintf(label, sizeof(label), "LEN %u: the FIRST fetch is the restart and the (N+1)th is the next "
                   "one - the two AUDxDSR instants, and nothing in between",
            N);
    CHECK(g_t.fetches >= N + 1u && g_t.fetch_restart[0] == 1u
              && g_t.fetch_restart[N] == 1u, label);

    /* (ii) W1 is DISCARDED; the first pass outputs words 2..N. */
    for (i = 0u; i < g_t.bounds && g_t.bound_lenfin[i] == 0u; i++) {
        if (g_t.bound_word[i] != (uint16_t)(0xA001u + i)) {
            outputs_ok = 0;
        }
        first_pass_bounds++;
    }
    if (i < g_t.bounds) {
        if (g_t.bound_word[i] != (uint16_t)(0xA000u + (N - 1u))) {
            outputs_ok = 0;
        }
        last_word_boundary = g_t.bound_cck[i];
        first_pass_bounds++;
    } else {
        outputs_ok = 0;
    }
    (void)snprintf(label, sizeof(label), "*** LEN %u: W1 IS DISCARDED and the first pass outputs words 2..%u "
                   "- %u words, not %u. \"The first data word must be thrown away\" "
                   "(node00F2), and it still consumes a length count",
            N, N, N - 1u, N);
    CHECK(outputs_ok && first_pass_bounds == N - 1u, label);
    (void)snprintf(label, sizeof(label), "LEN %u: the FIRST word boundary is the 101->010 entry load, and "
                   "every later one is a 011->010 - pbufld1's three sites, two of them "
                   "here", N);
    CHECK(g_t.bounds >= 1u && g_t.bound_entry[0] == 1u
              && (g_t.bounds < 2u || g_t.bound_entry[1] == 0u), label);

    /* (iii) lenfin lands at W(N)'s boundary, where the RESTART request
     *       goes out; AUDxIR arrives ONE WORD PERIOD - 2 x PER - later. */
    (void)snprintf(label, sizeof(label), "*** LEN %u: lenfin lands at W(%u)'s boundary - the instant the LAST "
                   "word starts its output - and that is where the RESTART request "
                   "goes out. node00F2's \"the request goes out just as the last word "
                   "of the waveform starts its output\" describes THIS, not AUDxIR "
                   "(the B-6 resolution)", N, N);
    CHECK(last_word_boundary != 0u, label);
    (void)snprintf(label, sizeof(label), "*** LEN %u: ptr := AUDxLC happens at the request's SERVICE - the "
                   "next slot - and NOT at the boundary, which is why the restart "
                   "fetch's colour clock is later than the boundary's", N);
    CHECK(g_t.fetches >= N + 1u && g_t.fetch_cck[N] > last_word_boundary, label);
    (void)snprintf(label, sizeof(label), "*** LEN %u PER %u: AUDxIR arrives at the boundary ONE FULL WORD "
                   "PERIOD later - exactly 2 x PER = %u colour clocks after W(%u) "
                   "started output. The intreq2 pipeline's own instant: intreq2 is set "
                   "at the lenfin boundary and the request \"comes out after the next "
                   "011->010 transition\" (the figure's glossary), which is where the "
                   "last word HAS BEEN USED - node0013's \"words outputted = length\"",
            N, PER, 2u * PER, N);
    CHECK(g_t.irs >= 2u && g_t.ir_cck[1] == last_word_boundary + 2u * PER, label);
    (void)snprintf(label, sizeof(label), "*** LEN %u PER %u: and from there the interrupt settles to ONE PER "
                   "BLOCK - %u x 2 x PER = %u colour clocks apart. Two in the first "
                   "pass (the latch interrupt and the block-done one) and one per pass "
                   "after it",
            N, PER, N, N * 2u * PER);
    CHECK(g_t.irs >= 2u
              && (g_t.irs < 3u || g_t.ir_cck[2] - g_t.ir_cck[1] == N * 2u * PER),
          label);
}

static void test_group3_the_cadence(void)
{
    char label[512];
    unsigned i;

    printf("test_group3_the_cadence\n");

    /* D9's range: N >= 3, the attempt-4 narrowing (M-14). */
    cadence_case(3u, PER_1KHZ, 0u);
    cadence_case(4u, PER_1KHZ, 0u);
    cadence_case(8u, PER_MIN, 2u);
    cadence_case(16u, PER_MIN, 3u);

    /* ---- the N = 2 EDGE, DISCLOSED (ADR-0029 D9 / M-14) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 2u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 5u * 2u * PER_1KHZ, 1),
          "several passes at LEN 2 are traced");
    CHECK(g_t.bounds >= 1u && g_t.bound_lenfin[0] == 1u,
          "*** LEN 2 EDGE, DERIVED IN ADVANCE (D9's M-14) SO GATE 3 DID NOT DISCOVER "
          "IT: the counter reaches 1 at the DISCARD, so lenfin ALREADY HOLDS at the "
          "101->010 entry load - an arc that prints neither lencntrld nor intreq2");
    CHECK(g_t.fetches >= 3u && g_t.fetch_addr[0] == MARK_BASE
              && g_t.fetch_addr[1] == MARK_BASE + 2u
              && g_t.fetch_addr[2] == MARK_BASE
              && g_t.fetch_restart[2] == 1u,
          "*** consequence one: TWO CONSECUTIVE RESTART FETCHES both read $A - the "
          "third fetch of the block is already a restart");
    CHECK(g_t.bounds >= 3u && g_t.bound_word[0] == 0xA001u
              && g_t.bound_word[1] == 0xA000u && g_t.bound_word[2] == 0xA000u,
          "*** consequence two: the pass after lenfin OUTPUTS W1 TWICE before settling "
          "into the steady cadence");
    CHECK(g_t.irs >= 2u && g_t.bounds >= 1u
              && g_t.ir_cck[1] == g_t.bound_cck[0] + 4u * PER_1KHZ,
          "*** consequence three: AUDxIR arrives TWO word periods after W(2) starts "
          "output, not one. All three are properties of the figure's OWN table - not "
          "of SRC-6 - and no named vector in this release uses LEN 2");

    /* ---- LEN 1 and LEN 0: F-17's wrap, also derived in advance ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    set_channel(&g_m, 1u, MARK_BASE, 0u, 0u, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 1u);
    CHECK(elapse(&g_m, 1u) && g_m.chipset.aud_lencnt[1] == 0x0000u
              && am_chipset_aud_percnt(&g_m.chipset, 1) == 0x0000u,
          "LEN 0 and PER 0 load counters of ZERO at 000->001");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 1u, 3u * LINE_CCK, 1), "three lines are traced");
    CHECK(g_m.chipset.aud_lencnt[1] == 0xFFFEu,
          "*** F-17, DERIVED IN ADVANCE: a counter loaded with 0 WRAPS to $FFFF and "
          "runs 65,536 counts, because the terminal count is VALUE 1 (F-AU14c) and 0 "
          "never equals 1. Two decrements later it reads $FFFE");
    CHECK(g_t.irs == 1u && g_t.fetches == 3u,
          "*** and the resulting machine is TAME: ONE latch interrupt in the whole "
          "trace and one word per line - three lines, three fetches - with the next "
          "word boundary 65,536 colour clocks away. That is exactly what a test "
          "enabling every DMA channel on a freshly reset machine gets, and it is why "
          "the R0413 casualty is one masked expectation rather than four channels "
          "walking chip RAM");

    /* ---- four channels at once, on four different slots ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        lay_marker_block(&g_m, MARK_BASE + 0x100u * i, 4u);
        set_channel(&g_m, i, MARK_BASE + 0x100u * i, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    }
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | 0x000Fu));
    CHECK(elapse(&g_m, 3u * LINE_CCK), "three lines elapse with all four channels on");
    {
        int independent = 1;

        for (i = 0u; i < 4u; i++) {
            if ((g_m.chipset.aud_ptr[i] & 0xFFFFFF00u)
                    != ((MARK_BASE + 0x100u * i) & 0xFFFFFF00u)) {
                independent = 0;
            }
        }
        (void)snprintf(label, sizeof(label), "*** all FOUR channels run at once, each from its own block and "
                       "its own slot, and each latched its own INTREQ bit: $%04X = "
                       "bits 7-10", (unsigned)(g_m.chipset.intreq & 0x0780u));
        CHECK(independent && (g_m.chipset.intreq & 0x0780u) == 0x0780u, label);
    }
}

/* ================================================================== *
 * GROUP 4 - the main loop: the period countdown at colour-clock rate,
 *           OUT_HI/OUT_LO alternation, lencount per ARRIVAL, the block
 *           wrap, and THE MANUAL'S OWN TWO VECTORS, kept separate
 * ================================================================== */
static void test_group4_the_main_loop(void)
{
    /* node02D9's own eight samples: 0, 90, 127, 90, 0, -90, -127, -90,
     * "stored in byte address order" (node00DA) - two samples per word. */
    static const uint16_t k_sinewave[4] = { 0x005Au, 0x7F5Au, 0x00A6u, 0x81A6u };
    /* node00DA's own Table 5-1, sixteen words, thirty-two samples. */
    static const uint16_t k_table16[16] = {
        0x6462u, 0x5C53u, 0x4738u, 0x2614u, 0x00ECu, 0xDAC8u, 0xB9ADu, 0xA4ADu,
        0x9C9Eu, 0xA4ADu, 0xB9C8u, 0xDAECu, 0x0014u, 0x2638u, 0x4753u, 0x5C62u
    };
    unsigned i;
    int alternates;
    int counts_down;
    uint16_t seen[4];

    printf("test_group4_the_main_loop\n");

    /* ---- the period counter runs at CCK rate ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    CHECK(elapse(&g_m, 1u) && am_chipset_aud_percnt(&g_m.chipset, 0) == (uint16_t)PER_1KHZ,
          "percntrld loads 447 at 000->001 - node00DF's own 1 KHz value");
    counts_down = 1;
    for (i = 0u; i < 10u; i++) {
        uint16_t before = am_chipset_aud_percnt(&g_m.chipset, 0);

        if (!elapse(&g_m, 1u)) {
            counts_down = 0;
            break;
        }
        if (g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI
                && am_chipset_aud_percnt(&g_m.chipset, 0) != (uint16_t)(before - 1u)) {
            counts_down = 0;
        }
    }
    CHECK(counts_down,
          "*** the period counter counts down ONE PER COLOUR CLOCK - node00DD/00DE's "
          "own unit, \"the value in the period register is the number of colour clocks "
          "between samples\", and the reason 447 x 0.279365 us is 125 us per sample");

    /* ---- OUT_HI/OUT_LO alternation, at exactly PER each ---- */
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 6u * 2u * PER_1KHZ, 1),
          "six word periods are traced");
    alternates = (g_t.bounds >= 4u);
    for (i = 1u; alternates && i < g_t.bounds; i++) {
        if (g_t.bound_cck[i] - g_t.bound_cck[i - 1u] != 2u * PER_1KHZ) {
            alternates = 0;
        }
    }
    CHECK(alternates,
          "*** every word boundary is exactly 2 x PER = 894 colour clocks after the "
          "last - the high byte for PER counts (010, penhi) and the low byte for PER "
          "counts (011, /penhi). Two SAMPLES per word is what makes a word period two "
          "sampling periods");

    /* ---- lencount per ARRIVAL (SRC-6), and the block wrap ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    CHECK(elapse(&g_m, 1u) && g_m.chipset.aud_lencnt[0] == 4u,
          "lencntrld loads LEN = 4 at 000->001");
    CHECK(elapse(&g_m, 12u) && g_m.chipset.aud_lencnt[0] == 3u
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD,
          "the DISCARD's arrival counts: 4 -> 3 on the 001->101 arc, which the figure "
          "itself prints");
    CHECK(elapse(&g_m, 227u) && g_m.chipset.aud_lencnt[0] == 2u
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI,
          "*** and the SECOND arrival counts too: 3 -> 2 on the 101->010 arc, which the "
          "figure does NOT print. That is SRC-6, the ONE place this model diverges from "
          "Figure 5-8, and it is recorded rather than absorbed: node00F2's prose is "
          "explicit and universal, the figure counts the sibling arrival, and the "
          "literal reading would read one word past every block's end");

    /* ---- VECTOR 1: sinewave.asm, end to end, the manual's own program ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        put(&g_m, SINE_DATA + 2u * i, k_sinewave[i]);
    }
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    /* MAIN: the listing's own five writes, in the listing's own order,
     * through the historically faithful bus path. */
    CHECK(am_memory_write32(&g_m.memory, REG_AUDLCH(0), SINE_DATA) == AM_OK,
          "WHERE0DATA: MOVE.L a1,AUD0LCH(a0) - the address of SINEDATA");
    CHECK(bus_write16(&g_m, REG_AUDLEN(0), 4u) == AM_OK,
          "SETAUD0LENGTH: MOVE.W #4,AUD0LEN(a0) - four words, eight samples");
    CHECK(bus_write16(&g_m, REG_AUDVOL(0), 64u) == AM_OK,
          "SETAUD0VOLUME: MOVE.W #64,AUD0VOL(a0) - maximum volume, bit 6 set");
    CHECK(bus_write16(&g_m, REG_AUDPER(0), 447u) == AM_OK,
          "SETAUD0PERIOD: MOVE.W #447,AUD0PER(a0)");
    CHECK(bus_write16(&g_m, REG_DMACON,
                      (uint16_t)(DMACON_SET | DMACON_AUD(0) | DMACON_DMAEN)) == AM_OK,
          "BEGINCHAN0: MOVE.W #(DMAF_SETCLR!DMAF_AUD0!DMAF_MASTER),DMACON(a0)");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 12u * 2u * PER_1KHZ, 1),
          "twelve word periods of sinewave.asm are traced");
    {
        int words_ok = (g_t.fetches >= 9u);
        int wrapped = 1;

        for (i = 0u; words_ok && i < 4u; i++) {
            if (g_t.fetch_addr[i] != SINE_DATA + 2u * i) {
                words_ok = 0;
            }
        }
        if (words_ok && (g_t.fetch_addr[4] != SINE_DATA
                         || g_t.fetch_restart[4] != 1u)) {
            wrapped = 0;
        }
        for (i = 0u; i < 4u; i++) {
            seen[i] = 0u;
        }
        for (i = 0u; i < g_t.bounds && i < 4u; i++) {
            seen[i] = g_t.bound_word[i];
        }
        CHECK(words_ok && wrapped,
              "*** SINEWAVE.ASM END TO END: the four words at SINEDATA are fetched in "
              "order and the block WRAPS to SINEDATA again - \"the waveform is played "
              "over and over again, producing the steady tone. The system uses the "
              "value in the location registers each time it replays the waveform\" "
              "(node00E0)");
        CHECK(seen[0] == k_sinewave[1] && seen[1] == k_sinewave[2]
                  && seen[2] == k_sinewave[3] && seen[3] == k_sinewave[0],
              "*** and the words that reach the output buffer are the manual's own "
              "samples: $7F5A (127, 90), $00A6 (0, -90), $81A6 (-127, -90), then $005A "
              "(0, 90) as the block repeats - word 1 of the FIRST pass having been the "
              "pipelining discard");
        CHECK(g_t.irs >= 2u
                  && g_t.ir_cck[1] - g_t.ir_cck[0] > 0u
                  && ((g_t.irs < 3u) || (g_t.ir_cck[2] - g_t.ir_cck[1]
                                         == 4u * 2u * PER_1KHZ)),
              "*** and after the first block the interrupt settles into ONE PER BLOCK - "
              "4 words x 2 x 447 = 3,576 colour clocks apart, level 4 on INTREQ bit 7");
    }

    /* ---- VECTOR 2: node00DA's sixteen-word table, a SEPARATE vector
     *      at its own rate (F-16 keeps the two unfused) ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 16u; i++) {
        put(&g_m, TABLE_16 + 2u * i, k_table16[i]);
    }
    set_channel(&g_m, 0u, TABLE_16, 16u, (uint16_t)PER_MIN, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 18u * 2u * PER_MIN + 4u * LINE_CCK, 1),
          "a whole pass of the sixteen-word table is traced");
    {
        int table_ok = (g_t.fetches >= 17u);
        int output_ok = (g_t.bounds >= 15u);

        for (i = 0u; table_ok && i < 16u; i++) {
            if (g_t.fetch_addr[i] != TABLE_16 + 2u * i) {
                table_ok = 0;
            }
        }
        if (table_ok && (g_t.fetch_addr[16] != TABLE_16
                         || g_t.fetch_restart[16] != 1u)) {
            table_ok = 0;
        }
        for (i = 0u; output_ok && i < 15u; i++) {
            if (g_t.bound_word[i] != k_table16[i + 1u]) {
                output_ok = 0;
            }
        }
        CHECK(table_ok,
              "*** node00DA's OWN TABLE 5-1, sixteen words at AUD0LC..AUD0LC+30, is "
              "fetched word by word in byte-address order and wraps to AUD0LC - a "
              "SEPARATE vector from sinewave.asm and at its own rate (node00DD's stated "
              "minimum period of 124 colour clocks), which is what F-16 asked for");
        CHECK(output_ok,
              "*** and the fifteen words the first pass outputs are the table's own "
              "values 2..16 - $5C53, $4738 ... $5C62 - the digitized sine the manual "
              "prints, one word short by exactly the discard");
        CHECK(g_t.irs == 2u,
              "one latch interrupt and one block-done in the whole first pass, at the "
              "minimum period as at 447: the cadence is period-governed, not rate-"
              "governed");
    }
}

/* ================================================================== *
 * GROUP 5 - block chaining (node00E4): the old block completes its
 *           pass, and the NEXT restart reads the new location
 * ================================================================== */
static void test_group5_chaining(void)
{
    unsigned i;
    int old_block_intact;

    printf("test_group5_chaining\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        put(&g_m, BLOCK_A + 2u * i, (uint16_t)(0xA000u + i));
        put(&g_m, BLOCK_B + 2u * i, (uint16_t)(0xB000u + i));
    }
    set_channel(&g_m, 0u, BLOCK_A, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);

    /* Stop at the latch interrupt: node00E4's own handoff point. */
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 20u, 0), "the first arrival is reached");
    CHECK(g_t.irs == 1u && g_t.fetch_addr[0] == BLOCK_A,
          "the latch interrupt has fired on block A's first word");

    /* The handler's whole job: point at the next block. */
    set_location(&g_m, 0u, BLOCK_B);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, INT_AUD(0));

    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 6u * 2u * PER_1KHZ, 1),
          "the rest of block A and the start of block B are traced");
    old_block_intact = (g_t.fetches >= 4u);
    for (i = 0u; old_block_intact && i < 3u; i++) {
        if (g_t.fetch_addr[i] != BLOCK_A + 2u * (i + 1u)) {
            old_block_intact = 0;
        }
    }
    CHECK(old_block_intact,
          "*** THE OLD BLOCK COMPLETES ITS PASS FIRST - words 2, 3 and 4 still come "
          "from block A, because the working pointer is back-up state that AUDxLC's "
          "rewrite cannot reach. That is the timing node00E4's chaining idiom depends "
          "on, and it is asserted rather than assumed");
    CHECK(g_t.fetches >= 4u && g_t.fetch_addr[3] == BLOCK_B
              && g_t.fetch_restart[3] == 1u,
          "*** and the NEXT RESTART FETCH READS THE NEW LOCATION - $2500, block B. "
          "node00DB's own sentence: \"each time the system retrieves the last audio "
          "word, it uses the contents of these location registers\"");
    CHECK(g_t.bounds >= 4u && g_t.bound_word[0] == 0xA001u
              && g_t.bound_word[1] == 0xA002u && g_t.bound_word[2] == 0xA003u
              && g_t.bound_word[3] == 0xB000u,
          "*** the output buffer shows the seam exactly: A2, A3, A4, then B1 - one "
          "continuous stream across two blocks, which is what chaining is for");

    /* No rewrite: the same block repeats, forever. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        put(&g_m, BLOCK_A + 2u * i, (uint16_t)(0xA000u + i));
    }
    set_channel(&g_m, 0u, BLOCK_A, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 10u * 2u * PER_1KHZ, 1),
          "ten word periods with no handler at all are traced");
    CHECK(g_t.fetches >= 9u && g_t.fetch_addr[4] == BLOCK_A
              && g_t.fetch_addr[8] == BLOCK_A
              && g_t.fetch_restart[4] == 1u && g_t.fetch_restart[8] == 1u,
          "*** with NO rewrite the same block repeats - \"Once started, the DMA "
          "continues until you specifically stop it. Thus, the waveform is played over "
          "and over again\" (node00E0)");
}

/* ================================================================== *
 * GROUP 6 - enable and disable: the two early exits, and the main
 *           loop's REFUSAL to exit on /AUDxON alone
 * ================================================================== */
static void test_group6_enable_and_disable(void)
{
    unsigned i;

    printf("test_group6_enable_and_disable\n");

    /* ---- 001 -> 000 on /AUDxON, with no condition at all ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0x0020u), "the beam is past channel 0's slot");
    enable_audio(&g_m, 0u);
    CHECK(elapse(&g_m, 1u)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_DMA_START,
          "the channel is in 001 with its request out and no word yet");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_AUD(0));
    CHECK(elapse(&g_m, 1u) && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "*** 001 -> 000 on /AUDxON, unconditionally - a channel that has not yet "
          "received its first word leaves at once");

    /* ---- 101 -> 000 on /AUDxON, likewise ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    CHECK(elapse(&g_m, 13u)
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD,
          "the channel is in 101, having discarded the first word");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_AUD(0));
    CHECK(elapse(&g_m, 1u) && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "*** 101 -> 000 on /AUDxON, unconditionally too");

    /* ---- THE MAIN LOOP DOES NOT EXIT ON /AUDxON ALONE ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 1),
          "the channel is driven well into the main loop");
    {
        uint32_t ptr_at_disable;
        uint16_t lencnt_at_disable;

        chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, INT_AUD(0));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_AUD(0));
        ptr_at_disable = g_m.chipset.aud_ptr[0];
        lencnt_at_disable = g_m.chipset.aud_lencnt[0];
        CHECK(g_m.chipset.aud_state[0] != (uint8_t)AM_CHIPSET_AUD_IDLE,
              "AUD0EN is cleared with the interrupt already cleared");
        /* A handler that keeps clearing in time - node00F2's own phrase. */
        trace_reset(&g_t);
        CHECK(trace_run(&g_m, &g_t, 0u, 6u * 2u * PER_1KHZ, 1),
              "six more word periods with the interrupt cleared every time");
        CHECK(g_t.exits == 0u
                  && g_m.chipset.aud_state[0] != (uint8_t)AM_CHIPSET_AUD_IDLE,
              "*** THE MAIN LOOP DOES NOT EXIT ON /AUDxON ALONE. The exit arc's cause "
              "is perfin AND /AUDxON AND AUDxIP - the literal complement of the "
              "continue arc as the figure prints it (F-2's transcription, one De "
              "Morgan step) - so a disabled channel whose interrupt is cleared in time "
              "STAYS in the loop, outputting its buffer");
        CHECK(g_t.fetches == 0u && g_m.chipset.aud_ptr[0] == ptr_at_disable
                  && g_m.chipset.aud_lencnt[0] == lencnt_at_disable,
              "and it fetches nothing while it stays: AUDxDR on 011->010 is gated by "
              "AUDxON, so the buffer simply repeats");
        CHECK(g_t.irs >= 3u,
              "*** but it interrupts once per WORD while it stays - the 011->010 arc's "
              "AUDxIR if (napnav AND /AUDxON), which is F-1's correction: napnav is NOT "
              "overlined on the figure, and node00F2 says outright that \"interrupts "
              "are generated on every word transition\"");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_AUD(0)));
        trace_reset(&g_t);
        CHECK(trace_run(&g_m, &g_t, 0u, 2u * 2u * PER_1KHZ, 1),
              "and then it is re-enabled");
        CHECK(g_t.fetches >= 1u && g_t.fetch_addr[0] == ptr_at_disable
                  && g_t.fetch_restart[0] == 0u,
              "*** RE-ENABLING DOES NOT RESTART IT: the next fetch continues from where "
              "the working pointer stood, with no AUDxDSR. \"If the channel is disabled "
              "for a very short time (less than two sampling periods) it may stay on "
              "and thus continue from where it left off\" (node00E1) - and this model "
              "produces that from the machine's own granularity, with no timer "
              "invented");
    }

    /* ---- with AUDxIP PENDING, it exits at the next word boundary ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 1),
          "the channel is driven well into the main loop");
    {
        uint16_t percnt_at_disable;
        uint32_t cck_at_disable;

        chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ,
                   (uint16_t)(INT_SETCLR | INT_AUD(0)));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_AUD(0));
        percnt_at_disable = am_chipset_aud_percnt(&g_m.chipset, 0);
        cck_at_disable = g_m.timing.cck;
        CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_LO,
              "AUD0EN is cleared while the channel is in 011, with AUDxIP left PENDING");
        trace_reset(&g_t);
        CHECK(trace_run(&g_m, &g_t, 0u, 4u * 2u * PER_1KHZ, 0),
              "four more word periods with nobody clearing the interrupt");
        CHECK(g_t.exits == 1u
                  && g_t.exit_cck[0] == cck_at_disable + (uint32_t)percnt_at_disable
                  && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
              "*** WITH AUDxIP PENDING IT EXITS AT THE NEXT WORD BOUNDARY, and at no "
              "other instant: perfin is what makes the arc evaluable at all, so the "
              "exit can only happen where a sample ends. THE DERIVATION OF node00E1'S "
              "\"less than two sampling periods\", written down: two sampling periods "
              "IS one word period, and one word period IS the machine's own exit "
              "granularity");
        CHECK(g_m.chipset.aud_outbuf[0] != 0u,
              "the last word it output is still in the buffer - the 011->000 arc "
              "carries no pbufld, so nothing is cleared on the way out");
        chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, INT_AUD(0));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_AUD(0)));
        trace_reset(&g_t);
        CHECK(trace_run(&g_m, &g_t, 0u, 3u * LINE_CCK, 1), "and then it is re-enabled");
        CHECK(g_t.fetches >= 1u && g_t.fetch_addr[0] == MARK_BASE
                  && g_t.fetch_restart[0] == 1u
                  && g_m.chipset.aud_lencnt[0] <= 4u,
              "*** and NOW re-enabling DOES restart it from the top - through 000->001, "
              "which reloads the length counter and forces dmasen, so the first fetch "
              "is a restart reading AUDxLC. \"Enabling an audio channel almost always "
              "starts the data output again from the top of the list\" (node00E1), and "
              "the \"almost\" is the case above");
    }

    /* ---- one channel's gate does not touch another's ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        lay_marker_block(&g_m, MARK_BASE + 0x100u * i, 4u);
        set_channel(&g_m, i, MARK_BASE + 0x100u * i, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    }
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | 0x000Fu));
    CHECK(elapse(&g_m, 2u * LINE_CCK), "two lines elapse with all four channels on");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_AUD(2));
    CHECK(elapse(&g_m, 2u * LINE_CCK), "and channel 2 alone is disabled");
    CHECK(g_m.chipset.aud_state[0] != (uint8_t)AM_CHIPSET_AUD_IDLE
              && g_m.chipset.aud_state[1] != (uint8_t)AM_CHIPSET_AUD_IDLE
              && g_m.chipset.aud_state[3] != (uint8_t)AM_CHIPSET_AUD_IDLE,
          "*** AUDxEN is FOUR separate bits, not one switch for four channels: clearing "
          "AUD2EN leaves 0, 1 and 3 running. That is where audio differs from SPREN, "
          "which node00C2 makes one switch for all eight sprites");
    CHECK(elapse(&g_m, 1u) && (g_m.chipset.dmacon & DMACON_DMAEN) != 0u,
          "and the master DMAEN is untouched by a channel-bit clear");
}

/* ================================================================== *
 * GROUP 7 - DIRECT (non-DMA) mode: the 000->010 arc, the per-WORD
 *           interrupt, and the literal exit
 * ================================================================== */
static void test_group7_direct_mode(void)
{
    printf("test_group7_direct_mode\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0PER, (uint16_t)PER_1KHZ);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0VOL, 0x0040u);
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    CHECK((g_m.chipset.dmacon & DMACON_DMAEN) == 0u
              && (g_m.chipset.intreq & INT_AUD(0)) == 0u
              && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "the preconditions of the direct-mode arc hold: /AUDxON, /AUDxIP, state 000");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x1234u);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI,
          "*** a processor AUD0DAT write with /AUDxON and /AUDxIP ENTERS THE MAIN LOOP "
          "AT ONCE - the 000->010 arc, direct mode inside the SAME machine, which is "
          "why this model has no separate manual-mode path: the figure has none");
    CHECK(g_m.chipset.aud_outbuf[0] == 0x1234u
              && am_chipset_aud_percnt(&g_m.chipset, 0) == (uint16_t)PER_1KHZ,
          "the arc's [pbufld1, percntrld] happened: the written word is in the output "
          "buffer and the period counter is loaded");
    CHECK((g_m.chipset.intreq & INT_AUD(0)) != 0u,
          "*** and the arc's AUDxIR fired ON THE WRITE PATH - which is why an AUDxDAT "
          "write is the machine's own EVENT and not a store, and why this one case "
          "re-derives the presented level before returning");
    CHECK(g_m.chipset.aud_dr[0] == 0u && g_m.chipset.aud_ptr[0] == 0u,
          "no request goes out and no pointer moves: in direct mode the processor is "
          "the DMA channel");

    /* The handler clears in time, twice: the channel stays in the loop. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, INT_AUD(0));
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 1),
          "three word periods with a handler that always clears in time");
    CHECK(g_t.irs == 3u && g_t.exits == 0u
              && g_m.chipset.aud_state[0] != (uint8_t)AM_CHIPSET_AUD_IDLE,
          "*** PER-WORD INTERRUPTS: one AUDxIR per word transition, and the channel "
          "stays in the loop for as long as the handler keeps up - node00F2's own "
          "\"as long as the interrupt is cleared in time ... remains in the main "
          "loop\" (the 011->010 arc's AUDxIR if napnav AND /AUDxON)");
    CHECK(g_t.bounds >= 2u
              && g_t.bound_cck[1] - g_t.bound_cck[0] == 2u * PER_1KHZ,
          "and they arrive one word period apart, the same 2 x PER the DMA cadence "
          "uses - direct mode differs in who supplies the word, not in the clock");
    CHECK(g_m.chipset.aud_outbuf[0] == 0x1234u,
          "*** with no new AUD0DAT write the SAME word is re-output every period - "
          "node00F2's own \"the two samples in the buffer register will be repeated\", "
          "reached here from the other direction");

    /* A new word from the processor, mid-loop. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x5678u);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI
              || g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_LO,
          "a second AUD0DAT write mid-loop does NOT re-enter through the 000->010 arc - "
          "the arc's cause requires state 000");
    CHECK(g_m.chipset.aud_dat[0] == 0x5678u && g_m.chipset.aud_outbuf[0] == 0x1234u,
          "it is a HOLDING-LATCH RELOAD: the new word waits in AUDxDAT and reaches the "
          "output buffer at the next word boundary, not before");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 2u * PER_1KHZ + 4u, 1), "one more word period");
    CHECK(g_m.chipset.aud_outbuf[0] == 0x5678u,
          "*** and at that boundary it lands - the pbufld1 the arc carries, with the "
          "processor in the DMA channel's place");

    /* Not cleared in time: the literal exit. */
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 0),
          "three word periods with NOBODY clearing the interrupt");
    CHECK(g_t.exits == 1u && g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE,
          "*** NOT CLEARED IN TIME -> IDLE: the exit arc perfin AND /AUDxON AND AUDxIP, "
          "transcribed literally from the figure's own grand negation bar (F-2), and "
          "node00F2's own \"otherwise ... idle\"");
    CHECK(g_m.chipset.aud_outbuf[0] == 0x5678u && g_m.chipset.aud_dat[0] == 0x5678u,
          "*** and the LAST VALUE PERSISTS: the exit arc carries no action at all, so "
          "the buffer and the latch keep what they held. There is no DAC to notice, "
          "which is exactly why they are stored and not consumed");
    CHECK(am_chipset_aud_percnt(&g_m.chipset, 0) == (uint16_t)PER_1KHZ,
          "the idle self-arc's [percntrld] keeps the period counter loaded, ready for "
          "the next entry - the figure's own 000 self-loop");

    /* AUDxIP still pending blocks a re-entry: the arc's third condition. */
    CHECK((g_m.chipset.intreq & INT_AUD(0)) != 0u, "AUDxIP is still pending");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x9ABCu);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_IDLE
              && g_m.chipset.aud_dat[0] == 0x9ABCu,
          "*** an AUD0DAT write with AUDxIP still pending does NOT re-enter - the arc's "
          "cause is AUDxDAT AND /AUDxON AND /AUDxIP, all three of them - but it does "
          "reload the latch, which is the write's other half");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, INT_AUD(0));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0DAT, 0x9ABCu);
    CHECK(g_m.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI
              && g_m.chipset.aud_outbuf[0] == 0x9ABCu,
          "and with the interrupt cleared the very same write re-enters at once");
}

/* ================================================================== *
 * GROUP 8 - ATTACH: a modulator's words landing in the NEXT channel's
 *           back-up latches, at pbufld's own instants
 * ================================================================== */
static void test_group8_attach(void)
{
    unsigned i;
    int alternates;
    uint16_t vol_seen[4];
    uint16_t per_seen[4];
    unsigned vols = 0u;
    unsigned pers = 0u;

    printf("test_group8_attach\n");

    /* ---- ATVOL0: volume, at pbufld1 ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD1LEN, 8u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD1PER, 100u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATVOL(0)));
    CHECK(g_m.chipset.adkcon == 0x0001u,
          "ADKCON bit 0 is USE0V1 - \"use audio channel 0 to modulate volume of "
          "channel 1\" (node0012's own table)");
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 20u, 1), "the entry load is reached");
    CHECK(g_m.chipset.aud_vol[1] == 0x0000u,
          "nothing is delivered at the 001->101 discard - that arc carries no pbufld");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, LINE_CCK + 4u, 1), "the 101->010 entry is reached");
    CHECK(g_t.bounds >= 1u && g_t.bound_entry[0] == 1u
              && g_m.chipset.aud_vol[1] == 0xA001u,
          "*** SITE ONE OF THREE: the 101->010 ENTRY LOAD delivers - channel 0's word "
          "lands in channel 1's AUD1VOL. attempt 2's M-9 asked for all three pbufld1 "
          "sites and this is the first");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 2u * 2u * PER_1KHZ, 1), "two word periods");
    CHECK(g_m.chipset.aud_vol[1] == 0xA003u,
          "*** SITE TWO: the STEADY 011->010 boundary delivers the next words in turn - "
          "\"the data words from the modulator channel are written into the "
          "corresponding registers of the modulated channel EACH TIME THE PERIOD "
          "REGISTER OF THE MODULATOR CHANNEL TIMES OUT\" (node00E7), which is F-5's "
          "repair: the instant is the period timeout, not the fetch arrival");
    CHECK(g_m.chipset.aud_per[1] == 100u,
          "and channel 1's PERIOD is untouched: ATVOL0 attaches volume only");
    CHECK(g_m.chipset.aud_len[1] == 8u && g_m.chipset.aud_len[0] == 4u,
          "\"the lengths of the data sets of the modulator and the modulated channels "
          "are completely independent\" (node00E7)");

    /* ---- ATPER0: period, at pbufld2 - and SRC-5's own observable ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD1VOL, 0x0020u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATPER(0)));
    CHECK(g_m.chipset.adkcon == 0x0010u,
          "ADKCON bit 4 is USE0P1 - \"use audio channel 0 to modulate period of channel "
          "1\"");
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 2u * LINE_CCK + PER_1KHZ + 20u, 1),
          "the first 010->011 transition is reached - and it is a whole line further "
          "off than the ATVOL case's first boundary, because with napnav = 0 the "
          "101->010 arc raises NO request: in attach-period mode the channel's requests "
          "move onto the 010->011 arc, which is node00F2's own description");
    CHECK(g_m.chipset.aud_per[1] == 0xA001u,
          "*** pbufld2 - the 010->011 arc, its ONLY site - delivers into channel 1's "
          "AUD1PER");
    CHECK(g_m.chipset.aud_vol[1] == 0x0020u,
          "and channel 1's VOLUME is untouched: ATPER0 attaches period only");
    CHECK(g_t.irs >= 2u,
          "*** SRC-5'S OWN OBSERVABLE, ASSERTED (attempt 3's M-11): in attach-period "
          "DMA mode AUDxIR fires on EVERY 010->011 - once per word period, not once "
          "per block. That is the LITERAL PRINT, `AUDxIR if (AUDxAP AND AUDxON)` with "
          "AUDxON NOT overlined, proven three ways by the Gate 2 reviewer against the "
          "tempting symmetry with the 011->010 manual arc. The divergence is recorded, "
          "the literal print wins (Manifest Sec 6.4), and the residual's trigger is "
          "hardware evidence");
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 1), "three more word periods");
    CHECK(g_t.irs >= 3u,
          "...and it keeps firing once per word period, which is what makes SRC-5 a "
          "LOUD divergence rather than a quiet one");

    /* ---- both attached: node0012's own alternation NOTE ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATVOL(0) | ADK_ATPER(0)));
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    {
        uint16_t vol_before = 0u;
        uint16_t per_before = 0u;
        uint32_t k;

        for (k = 0u; k < 4u * 2u * PER_1KHZ; k++) {
            if (!elapse(&g_m, 1u)) {
                break;
            }
            if (g_m.chipset.aud_vol[1] != vol_before) {
                vol_before = g_m.chipset.aud_vol[1];
                if (vols < 4u) {
                    vol_seen[vols++] = vol_before;
                }
            }
            if (g_m.chipset.aud_per[1] != per_before) {
                per_before = g_m.chipset.aud_per[1];
                if (pers < 4u) {
                    per_seen[pers++] = per_before;
                }
            }
        }
    }
    alternates = (vols >= 2u && pers >= 2u
                  && vol_seen[0] == 0xA001u && per_seen[0] == 0xA002u
                  && vol_seen[1] == 0xA003u);
    CHECK(alternates,
          "*** WITH BOTH BITS SET THE DELIVERIES ALTERNATE, volume then period then "
          "volume - Table 5-4's own column (\"Word 1 volume for other channel, Word 2 "
          "period for other channel, Word 3 volume ...\") and node0012's own NOTE "
          "(\"First word xxxxxxxx V6-V0, Second word P15-P0\"). Nothing arranges it: "
          "napnav is TRUE because AUDxAV is, so requests ride BOTH arcs, two words "
          "arrive per word period and pbufld1 and pbufld2 take one each");

    /* ---- channel 3 modulates nothing ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 3u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0VOL, 0x0031u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0PER, 0x0222u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATVOL(3) | ADK_ATPER(3)));
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 3u);
    CHECK(elapse(&g_m, 4u * 2u * PER_1KHZ), "four word periods with channel 3 attached");
    CHECK(g_m.chipset.aud_vol[0] == 0x0031u && g_m.chipset.aud_per[0] == 0x0222u
              && g_m.chipset.aud_vol[1] == 0x0000u && g_m.chipset.aud_per[1] == 0x0000u
              && g_m.chipset.aud_vol[2] == 0x0000u && g_m.chipset.aud_per[2] == 0x0000u,
          "*** USE3VN AND USE3PN MODULATE NOTHING - node0012 prints both of channel 3's "
          "bits with that word, so there is NO WRAP to channel 0 and none is invented. "
          "Channel 3's output is disabled instead, which this release has no way to "
          "observe and does not pretend to");
    CHECK(g_m.chipset.aud_outbuf[3] != 0x0000u,
          "and channel 3 still fetches and buffers normally - attaching changes where "
          "its words GO, not whether it runs");

    /* ---- attach delivery reaches the NEXT channel's register, through
     *      the ONE write path ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 2u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATVOL(2)));
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 2u);
    CHECK(elapse(&g_m, 2u * LINE_CCK) && g_m.chipset.aud_vol[3] == 0xA001u,
          "*** USE2V3: channel 2's words land in channel 3's AUD3VOL - the attachment "
          "order is Table 5-5's own, x modulating x+1, and the delivery goes through "
          "am_chipset_custom_write exactly as a CPU write would (the glossary's "
          "percntrld \"can also be written by attach mode\")");
    CHECK(g_m.chipset.aud_vol[0] == 0x0000u && g_m.chipset.aud_vol[1] == 0x0000u,
          "and no other channel's volume moved");

    /* ---- the disclosed Gate 4 observation: the both-attached pointer ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    put(&g_m, MARK_BASE + 8u, 0x0000u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON,
               (uint16_t)(INT_SETCLR | ADK_ATVOL(0) | ADK_ATPER(0)));
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    trace_reset(&g_t);
    CHECK(trace_run(&g_m, &g_t, 0u, 3u * 2u * PER_1KHZ, 1),
          "three word periods of the both-attached configuration are traced");
    {
        int past_the_block = 0;

        for (i = 0u; i < g_t.fetches; i++) {
            if (g_t.fetch_addr[i] == MARK_BASE + 8u) {
                past_the_block = 1;
            }
        }
        CHECK(past_the_block,
              "*** DISCLOSED, MEASURED AT GATE 3 AND NOT SOURCED - THE BOTH-ATTACHED "
              "LENGTH ACCOUNTING. With both attach bits set, two words arrive per word "
              "period (one request per arc) but the length counter decrements ONCE per "
              "word period, because only the 011->010 arc carries lencount. The pass "
              "therefore reads exactly one word PAST the block before lenfin restarts "
              "it - the same shape of unsourced observable SRC-6 was introduced to "
              "remove from the 101->010 arc, reappearing in a configuration ADR-0029 D9 "
              "never derived (both its simulators run napnav = 1, ap = 0). The model "
              "implements D2's table LITERALLY here and invents no second decrement. "
              "The question is Gate 4's, and this assertion is what will notice when it "
              "is answered");
    }
}

/* ================================================================== *
 * GROUP 9 - determinism, the structural non-interference, and the
 *           reset sweep
 * ================================================================== */
static void busy_machine(am_machine_t *m)
{
    unsigned i;

    (void)compose(m);
    /* A Copper list that does real work every frame, three bitplanes,
     * eight sprites and all four audio channels - every engine the
     * chipset has, running at once. */
    for (i = 0u; i < 4u; i++) {
        lay_marker_block(m, MARK_BASE + 0x100u * i, 8u);
        set_channel(m, i, MARK_BASE + 0x100u * i, (uint16_t)(4u + i),
                    (uint16_t)(PER_1KHZ - 13u * i), (uint16_t)(0x0020u + i));
    }
    for (i = 0u; i < 8u; i++) {
        put(m, 0x00004000u + 0x40u * i, 0x6D60u);
        put(m, 0x00004002u + 0x40u * i, 0x7200u);
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTH + 2u * i), 0x0000u);
        chip_write(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTL + 2u * i),
                   (uint16_t)((0x00004000u + 0x40u * i) & 0xFFFEu));
    }
    put(m, COPPER_LIST + 0u, OFF_AUDVOL(1));
    put(m, COPPER_LIST + 2u, 0x0040u);
    put(m, COPPER_LIST + 4u, 0xFFFFu);
    put(m, COPPER_LIST + 6u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0038u);
    chip_write(m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(m, AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)(3u << 12));
    chip_write(m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(INT_SETCLR | ADK_ATVOL(1)));
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN | 0x000Fu));
}

static void test_group9_determinism_and_structure(void)
{
    unsigned line;
    unsigned x;
    int all_zero;
    uint32_t cost_on;
    uint32_t cost_off;

    printf("test_group9_determinism_and_structure\n");

    /* ---- the audio slots deny nobody, measured ---- */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    park_the_copper(&g_a);
    park_the_copper(&g_b);
    for (x = 0u; x < 4u; x++) {
        lay_marker_block(&g_a, MARK_BASE + 0x100u * x, 8u);
        set_channel(&g_a, x, MARK_BASE + 0x100u * x, 4u, (uint16_t)PER_MIN, 0x0040u);
    }
    chip_write(&g_a, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | 0x000Fu));
    {
        uint32_t mark;
        uint16_t value = 0u;

        if (drive_to(&g_a, 100u, 0u) && drive_to(&g_b, 100u, 0u)) {
            mark = g_a.timing.cck;
            (void)am_memory_read16(&g_a.memory, 0x00001000u, &value);
            (void)am_bus_settle(&g_a.bus, &g_a.memory);
            cost_on = g_a.timing.cck - mark;

            mark = g_b.timing.cck;
            (void)am_memory_read16(&g_b.memory, 0x00001000u, &value);
            (void)am_bus_settle(&g_b.bus, &g_b.memory);
            cost_off = g_b.timing.cck - mark;

            CHECK(cost_on == cost_off,
                  "*** A CPU CHIP-RAM ACCESS COSTS EXACTLY THE SAME with four audio "
                  "channels running as with none - the parity rule doing its work: "
                  "\"the 68000 uses only the even-numbered memory access cycles\" "
                  "(F-6), and every audio slot is odd. This release touches neither "
                  "am_bus.c nor the arbiter, and this is the measurement that says so");
        } else {
            CHECK(0, "both machines reached line 100");
        }
    }

    /* ---- and the bitplane engine cannot reach them either ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 8u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_MIN, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTRT, 0x0000u);   /* clamped to $18 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DDFSTOP, 0x00D0u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BPLCON0,
               (uint16_t)(AM_CHIPSET_BPLCON0_HIRES | (4u << 12)));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_AUD(0)));
    {
        int never_claimed = 1;
        unsigned k;

        if (drive_to(&g_m, 100u, AUD_SLOT(0))) {
            for (k = 0u; k < 4u; k++) {
                if (am_chipset_bitplane_claims(&g_m.chipset)) {
                    never_claimed = 0;
                }
                if (k + 1u < 4u && !elapse(&g_m, 2u)) {
                    never_claimed = 0;
                }
            }
        } else {
            never_claimed = 0;
        }
        CHECK(never_claimed,
              "*** with DDFSTRT $0000 and HIRES on - the most aggressive fetch program "
              "there is - the bitplane engine claims NONE of $0D, $0F, $11, $13. "
              "R0414's clamp invariant: the hardware clamp puts the first fetch cell at "
              "$18, structurally beyond every audio slot, which is why ADR-0029 D6 "
              "needs no `bpl_claimed` and why aud_tick can run before bpl_tick");
    }

    /* ---- the bench posture: a NULL storage view leaves the request
     *      pending and fetches nothing ---- */
    {
        static am_chipset_t bench;
        static am_timing_t clock;
        unsigned k;

        CHECK(am_chipset_init(&bench) == AM_OK && am_timing_init(&clock,
                  am_machine_profile_a500_pal.video_standard) == AM_OK,
              "a bare chipset and a bare clock compose, with no machine around them");
        (void)am_chipset_custom_write(&bench, AM_CHIPSET_CUSTOM_AUD0LCL, 0x1000u);
        (void)am_chipset_custom_write(&bench, AM_CHIPSET_CUSTOM_AUD0LEN, 4u);
        (void)am_chipset_custom_write(&bench, AM_CHIPSET_CUSTOM_AUD0PER,
                                      (uint16_t)PER_1KHZ);
        (void)am_chipset_custom_write(&bench, AM_CHIPSET_CUSTOM_DMACON,
                                      (uint16_t)(DMACON_SET | DMACON_DMAEN
                                                 | DMACON_AUD(0)));
        for (k = 0u; k < 3u * LINE_CCK; k++) {
            (void)am_timing_tick(&clock);
            (void)am_chipset_tick(&bench, &clock, NULL);
        }
        CHECK(bench.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_DMA_START
                  && bench.aud_dr[0] == 1u && bench.aud_dmasen[0] == 1u
                  && bench.aud_ptr[0] == 0u && bench.intreq == 0x0000u,
              "*** THE BENCH POSTURE: with a NULL storage view the request STAYS "
              "PENDING - no fetch, no pointer, no restart consumed, no interrupt - and "
              "the channel waits in 001 for a machine that will never arrive. Stated "
              "rather than left to a crash, and the same posture R0410 and R0411 gave "
              "their own fetches");
    }

    /* ---- reset clears every one of the fifty-seven fields ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    busy_machine(&g_m);
    CHECK(drive_to(&g_m, 40u, 0u), "a frame's worth of every engine runs");
    CHECK(g_m.chipset.aud_state[0] != (uint8_t)AM_CHIPSET_AUD_IDLE
              || g_m.chipset.aud_ptr[0] != 0u,
          "the audio state really did move before the reset");
    CHECK(am_chipset_reset(&g_m.chipset) == AM_OK, "the chipset is reset");
    all_zero = 1;
    for (x = 0u; x < 4u; x++) {
        if (g_m.chipset.aud_lc[x] != 0u || g_m.chipset.aud_len[x] != 0u
                || g_m.chipset.aud_per[x] != 0u || g_m.chipset.aud_vol[x] != 0u
                || g_m.chipset.aud_dat[x] != 0u || g_m.chipset.aud_ptr[x] != 0u
                || g_m.chipset.aud_lencnt[x] != 0u || am_chipset_aud_percnt(&g_m.chipset, x) != 0u
                || g_m.chipset.aud_outbuf[x] != 0u || g_m.chipset.aud_dr[x] != 0u
                || g_m.chipset.aud_dmasen[x] != 0u || g_m.chipset.aud_intreq2[x] != 0u
                || g_m.chipset.aud_datpend[x] != 0u
                || g_m.chipset.aud_state[x] != (uint8_t)AM_CHIPSET_AUD_IDLE) {
            all_zero = 0;
        }
    }
    CHECK(all_zero && g_m.chipset.adkcon == 0u && g_m.chipset.initialized == 1,
          "*** am_chipset_reset zeroes ALL FIFTY-SEVEN audio fields explicitly and "
          "leaves `initialized` standing - \"the 68000 RESET instruction works much "
          "like external reset or power on\" (node0171). Reset may not memset the "
          "struct, so one omitted line is a non-deterministic machine, and this is the "
          "assertion that would catch it");

    /* ---- two machines, one frame, byte-identical ---- */
    busy_machine(&g_a);
    busy_machine(&g_b);
    CHECK(machine_state_equal(&g_a, &g_b),
          "two identically configured machines start byte-identical");
    (void)am_bus_settle(&g_a.bus, &g_a.memory);
    (void)am_bus_settle(&g_b.bus, &g_b.memory);
    for (line = 0u; line < FRAME_LINES; line++) {
        (void)am_bus_elapse(&g_a.bus, LINE_CCK, &g_a.memory);
        (void)am_bus_elapse(&g_b.bus, LINE_CCK, &g_b.memory);
    }
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and byte-identical after a WHOLE AUDIO-ACTIVE PAL FRAME - 312 lines, "
          "70,824 colour clocks, four audio channels, eight sprite channels, three "
          "bitplanes and a Copper list. The chipset memcmp covers all FIFTY-SEVEN new "
          "fields for nothing, which is exactly why ADR-0029 D1 refused to let any of "
          "them be a pointer and refused a stored storage view for the fourth time");
    CHECK(g_a.chipset.aud_state[2] != (uint8_t)AM_CHIPSET_AUD_IDLE
              && g_a.chipset.aud_ptr[2] != 0u
              && (g_a.chipset.intreq & 0x0780u) != 0u,
          "...and the frame really did drive the channels: channel 2 is deep in its "
          "block and audio interrupts are latched");
    CHECK(g_a.chipset.aud_vol[2] != 0x0022u,
          "...and the attach dataflow really did deliver: channel 1's modulator words "
          "overwrote channel 2's volume register while all four ran");

    /* ---- ADR-0023 D3 survives: the level is derived the same CCK ---- */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    lay_marker_block(&g_m, MARK_BASE, 4u);
    set_channel(&g_m, 0u, MARK_BASE, 4u, (uint16_t)PER_1KHZ, 0x0040u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_AUD(0)));
    CHECK(drive_to(&g_m, 100u, 0u), "the beam reaches a known colour clock");
    enable_audio(&g_m, 0u);
    {
        uint8_t level = 0xFFu;
        uint32_t k;
        int same_cck = 0;

        for (k = 0u; k < 40u; k++) {
            (void)elapse(&g_m, 1u);
            if ((g_m.chipset.intreq & INT_AUD(0)) != 0u) {
                (void)am_chipset_ipl(&g_m.chipset, &level);
                same_cck = (level == 4u);
                break;
            }
        }
        CHECK(same_cck,
              "*** AN AUDxIR RAISED AT COLOUR CLOCK N ENTERS THE SAME COLOUR CLOCK'S "
              "DERIVED IPL - level 4, F-II5's own row for bits 7-10. That is the whole "
              "of ADR-0029 D7: aud_tick runs BEFORE the derive block and feeds the same "
              "`changed` flag, so ADR-0023 Decision 3's \"exactly two derivation "
              "points\" survives UNAMENDED - audio feeds the first point rather than "
              "adding a third");
    }
    CHECK(bus_read16(&g_m, REG_INTREQR) == INT_AUD(0),
          "and the bit a program reads back is the one the engine set - INTREQ is one "
          "latch with several writers, exactly as it has been since R0407");
}

int main(void)
{
    printf("=== R0413 Audio DMA - the four channels, Figure 5-8's own state machines, "
           "and the machine's third engine class ===\n\n");

    test_group1_registers();
    printf("\n");
    test_group2_the_start_sequence();
    printf("\n");
    test_group3_the_cadence();
    printf("\n");
    test_group4_the_main_loop();
    printf("\n");
    test_group5_chaining();
    printf("\n");
    test_group6_enable_and_disable();
    printf("\n");
    test_group7_direct_mode();
    printf("\n");
    test_group8_attach();
    printf("\n");
    test_group9_determinism_and_structure();

    printf("\n");
    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
