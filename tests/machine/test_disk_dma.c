/*
 * test_disk_dma.c
 *
 * Host-Side Automated Validation for R0416 - Custom Chipset: DISK DMA
 * (ADR-0031 revision 4 + the attempt-4 condition pass, Accepted subject
 * to ratification after FOUR Gate 2 attempts - three FAILs and a PASS
 * WITH CONDITIONS). Same tiny, dependency-free [PASS]/[FAIL] style as
 * every other test file here.
 *
 * The NINE groups below are the nine
 * releases/R0416_Disk_DMA/docs/disk_dma_design.md Sec 4 names, in its
 * order, and specification S-5
 * (releases/R0416_Disk_DMA/specs/disk_dma_implementation.md) makes that
 * list binding.
 *
 * WHAT IS UNDER TEST. The disk controller is the fixed grid's disk
 * region's FIRST CONSUMER ($07/$09/$0B, R0414's corrected anchors) and
 * the model's FIRST MEMORY-WRITING DMA CHANNEL (ADR-0031 D9). Five
 * genuinely new shapes ride with it, and every assertion below is about
 * one of them:
 *
 *   THE DOUBLE-WRITE ARMING   node0192's own five-step sequence: "the
 *                             DMAEN bit in the DSKLEN register must be
 *                             turned on twice in order to actually
 *                             enable the disk DMA hardware"
 *   THE DRIVE BOUNDARY        am_chipset_disk_input / _output - this
 *                             release's TEST-INJECTION SEAM and nothing
 *                             more (ADR-0031 D2, M-3: a real ADF layer
 *                             WILL extend it)
 *   THE EARLY-READ REGISTER   DSKDATR $008, node0060's own "ER" class
 *   THE WRITE PATH            one word per fixed slot into chip RAM
 *                             through am_memory_storage_write16
 *   THE READ-EFFECT REGISTER  DSKBYTR $01A - the first register in this
 *                             model with BOTH a readable value and a
 *                             read side effect
 *
 * THE ORACLES, and there are two, neither of them this implementation:
 *
 *   1. THE MANUAL'S OWN WORDS, quoted at the assertion that rests on
 *      them: node0192 (Table 8-6, the five-step interlock, the two
 *      documented hardware bugs), node0193 (Table 8-7, DSKBYTR's five
 *      fields and DMAON's THREE-WAY AND), node0194 (Table 8-8,
 *      ADKCON's WORDSYNC), node0195 (DSKSYNC: discard-until-match,
 *      "DMA will start with the following word", "the controller will
 *      resync every time the word match is found", and the DSKSYN
 *      INTREQ bit's INDEPENDENCE from WORDSYNC), node0060 (the address
 *      table and the ER legend), node0031 (DSKBLK at length 0).
 *   2. ADR-0031's own decisions D1-D9, which the design's Sec 4 turns
 *      into these nine groups. Where a decision is a CONVENTION
 *      (CC-25/CC-26/CC-27, SRC-7) or a DISCLOSURE (D5's two recorded
 *      bugs), the assertion says so in its own message, so the
 *      divergence stays visible in the test output rather than only in
 *      a document (group 7 is entirely that).
 *
 * WHAT IS DELIBERATELY NOT ASSERTED, because it does not exist (F-DK7,
 * ADR-0031 D2): there is NO DRIVE, NO MEDIUM and NO ADF LAYER. Nothing
 * here models drive selection, motor, head step, index or write
 * protection; the two boundary entries carry WORDS and nothing else,
 * and the ADF layer's trigger stays intact. The absent-drive posture is
 * asserted (group 3) precisely because it is the posture this release
 * ships with.
 *
 * THE TWO WRITE PATHS, exactly as R0410's, R0411's, R0412's and
 * R0413's suites use them:
 *
 *   chip_write() - am_chipset_custom_write directly. Costs NO machine
 *                  time, so the controller can be armed at an exactly
 *                  known colour clock. Every timing assertion needs
 *                  that precision.
 *   bus_*()      - am_memory_read/write through $DFF000, the
 *                  historically faithful path. Group 1 drives the SEVEN
 *                  new addresses' decode with it, in both directions
 *                  and including the byte lanes, and group 5 reads
 *                  DSKBYTR through it because THAT is the const path
 *                  whose read side effect is the release's new surface.
 *
 * PAL IS THE PROFILE THROUGHOUT (am_machine_init's own): 227 CCK per
 * line, 312 lines, so hpos runs $00-$E2 and all three disk positions
 * ($07, $09, $0B) exist on every line of every frame.
 *
 * NO EXTERNAL ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are
 * CPU-only and never touch $DFF000 or Paula. Disclosed per R0402 S-6's
 * precedent - the evidence below is purpose-built assertions against
 * the quoted AHRM nodes of the release's own research record
 * F-DK1..F-DK9.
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
 * The SEVEN addresses this release adds (ADR-0031 D6), spelled as
 * literals from node0060's own address table: a test that imports its
 * oracle from the implementation proves nothing.
 * ------------------------------------------------------------------ */
#define REG_DSKDATR   0x00DFF008u   /* ER, read  - "Disk data early read" */
#define REG_DSKBYTR   0x00DFF01Au   /* R,  read  - byte + status         */
#define REG_DSKPTH    0x00DFF020u   /* W, high 3 bits                    */
#define REG_DSKPTL    0x00DFF022u   /* W, low 15 bits                    */
#define REG_DSKLEN    0x00DFF024u   /* W, DMAEN/WRITE/LENGTH             */
#define REG_DSKDAT    0x00DFF026u   /* W, "Disk DMA data write"          */
#define REG_DSKSYNC   0x00DFF07Eu   /* W, the sync pattern               */

/* The window's neighbours the assertions lean on. */
#define REG_DMACONR   0x00DFF002u
#define REG_DMACON    0x00DFF096u
#define REG_INTREQ    0x00DFF09Cu
#define REG_INTREQR   0x00DFF01Eu
#define REG_INTENA    0x00DFF09Au
#define REG_ADKCON    0x00DFF09Eu
#define REG_ADKCONR   0x00DFF010u

/* The Copper's MOVE names a register OFFSET (IR1 bits 8-1, F-CP2), so a
 * list names $024 where the CPU names $DFF024. */
#define OFF_DSKLEN    0x0024u
#define OFF_DSKPTH    0x0020u
#define OFF_DSKPTL    0x0022u

/* F-AG5's Table 7-6, transcribed: DSKEN is bit 4, DMAEN bit 9. */
#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_DSKEN  0x0010u
#define DMACON_BPLEN  0x0100u
#define DMACON_COPEN  0x0080u
#define DMACON_SPREN  0x0020u
#define DMACON_AUD(x) ((uint16_t)(1u << (x)))

/* F-DK6 / node0196 / node016D: DSKBLK is INTREQ bit 1 (level 1), DSKSYN
 * INTREQ bit 12 (level 5). */
#define INT_DSKBLK    0x0002u
#define INT_DSKSYN    0x1000u
#define INT_AUD(x)    ((uint16_t)(0x0080u << (x)))
#define INT_SETCLR    0x8000u
#define INT_INTEN     0x4000u

/* node0194's Table 8-8: WORDSYNC is ADKCON bit 10. */
#define ADK_SET       0x8000u
#define ADK_WORDSYNC  0x0400u

/* node0192's Table 8-6: DSKLEN bit 15 DMAEN, bit 14 WRITE, 13-0 LENGTH. */
#define DSKLEN_DMAEN  0x8000u
#define DSKLEN_WRITE  0x4000u

/* node0193's Table 8-7, the four named status bits. */
#define BYTR_DSKBYT    0x8000u
#define BYTR_DMAON     0x4000u
#define BYTR_DISKWRITE 0x2000u
#define BYTR_WORDEQUAL 0x1000u

/* THE SLOT MAP, THE TEST'S OWN TRANSCRIPTION of R0414's reading of
 * Figure 6-9: the disk region is $07-$0B, three cells. Group 3 asserts
 * every recorded transfer position against am_chipset_slot_class - the
 * FROZEN R0395 function - so the formula and the grid cannot part
 * company silently. */
#define DSK_SLOT(n)   ((uint16_t)(0x0007u + 2u * (unsigned)(n)))

/* The 18-bit word pointer's live field, bits 18:1 (F-DK1, BPLxPT's
 * shape). */
#define PT_MASK       0x0007FFFEu

/* The magic MFM sync mark node0195 names outright: "Typically the
 * DSKSYNC will be set to the magic MFM sync mark value, $4489". */
#define SYNC_MARK     0x4489u

/* Chip-RAM layout. */
#define READ_BUF      0x00004000u   /* where read DMA lands            */
#define WRITE_BUF     0x00004200u   /* what write DMA sends            */
#define COPPER_PARK   0x00002800u

/* PAL: 227 CCK per line, 312 lines. */
#define LINE_CCK      227u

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

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/* One word into chip RAM through the UNTIMED storage path, so that
 * laying out a buffer costs no machine time. */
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

/* The 18-bit pointer, composed the way F-DK1 says the halves compose:
 * DSKPTH bits 18:16, DSKPTL bits 15:1. Written through the chipset path
 * so the beam does not move. */
static void set_pointer(am_machine_t *m, uint32_t address)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DSKPTH, (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_DSKPTL, (uint16_t)(address & 0xFFFEu));
}

/* node0192 step 1: "Enable disk DMA in the DMACON register". */
static void enable_disk_dma(am_machine_t *m)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_DSKEN));
}

/* node0192 steps 2-4, walked literally: force off, then the value
 * twice. The SECOND write is what starts the DMA. */
static void arm(am_machine_t *m, uint16_t dsklen_value)
{
    chip_write(m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_WRITE);   /* $4000 */
    chip_write(m, AM_CHIPSET_CUSTOM_DSKLEN, dsklen_value);
    chip_write(m, AM_CHIPSET_CUSTOM_DSKLEN, dsklen_value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static int is_disk_slot(uint16_t hpos)
{
    return hpos == DSK_SLOT(0) || hpos == DSK_SLOT(1) || hpos == DSK_SLOT(2);
}

/* The FROZEN R0395 function's answer for a position - the grid oracle
 * group 3 asserts every transfer against. */
static int grid_says_disk(uint16_t hpos)
{
    am_slot_class_t cls = AM_SLOT_CLASS_FREE;

    if (am_chipset_slot_class(hpos, &cls) != AM_OK) {
        return 0;
    }
    return cls == AM_SLOT_CLASS_DISK;
}

/* ------------------------------------------------------------------ *
 * THE TRACE RECORDER - this suite's one instrument.
 *
 * It advances machine time ONE COLOUR CLOCK AT A TIME and derives every
 * event from state the chipset already holds, exactly as
 * test_audio_dma's trace_run and test_sprite_dma's scan_stolen_slots
 * do. Nothing is instrumented inside the implementation.
 *
 *   A TRANSFER is recorded when `dsk_pt` moves across a colour clock -
 *   the engine's own contract is that the pointer advances by exactly
 *   two per transferred word, so the pointer IS the event. The word is
 *   then read back from chip RAM (read DMA) or drained from the drive
 *   boundary's output side (write DMA).
 *   DSKBLK and DSKSYN are recorded as EDGES of their INTREQ bits, for
 *   the reason test_audio_dma states about AUDxIR: the latch is one bit
 *   wide, so a raise into a bit already set is invisible to a program
 *   and must be invisible to the recorder too.
 * ------------------------------------------------------------------ */
#define TRACE_MAX 64u

typedef struct {
    unsigned moves;
    uint32_t move_cck[TRACE_MAX];
    uint16_t move_hpos[TRACE_MAX];
    uint32_t move_addr[TRACE_MAX];
    uint16_t move_word[TRACE_MAX];
    uint8_t  move_drained[TRACE_MAX];   /* write DMA: a word was presented */

    unsigned blks;
    uint32_t blk_cck[TRACE_MAX];

    /*
     * TWO DSKSYN COUNTERS, and the split is a REPAIR recorded rather
     * than quietly made (the R0413 precedent, whose own recorder was
     * rewritten at Gate 3 for a comparable reason).
     *
     * The recorder was first written with ONE counter, sampled per
     * colour clock like DSKBLK's. It never fired. The cause is
     * architectural and worth keeping in the test: DSKSYN is raised by
     * am_chipset_disk_input, which runs when the DRIVE calls it -
     * OUTSIDE am_chipset_tick and therefore outside any colour clock -
     * so by the time the next clock is entered the bit is already set
     * and there is no edge left to see. That is exactly why the input
     * path re-derives the presented level itself instead of folding
     * into the tick's `changed` flag.
     *
     * So `syns` is sampled AT THE FEED, where the event actually
     * happens, and `syns_in_cck` stays as a per-colour-clock probe
     * whose SILENCE is an assertion in its own right: the engine never
     * raises DSKSYN, only the drive boundary does.
     */
    unsigned syns;
    uint32_t syn_cck[TRACE_MAX];
    unsigned syns_in_cck;
} dsk_trace_t;

static void trace_reset(dsk_trace_t *t)
{
    memset(t, 0, sizeof(*t));
}

/*
 * ONE COLOUR CLOCK, recorded. `write_mode` selects where the moved word
 * is recovered from; the caller knows which direction it armed.
 */
static int dsk_step(am_machine_t *m, dsk_trace_t *t, int write_mode)
{
    uint32_t pt_before = m->chipset.dsk_pt;
    uint16_t hpos_entered = (uint16_t)((m->timing.cck + 1u) % LINE_CCK);
    uint8_t blk_before = (uint8_t)((m->chipset.intreq & INT_DSKBLK) != 0u);
    uint8_t syn_before = (uint8_t)((m->chipset.intreq & INT_DSKSYN) != 0u);

    if (!elapse(m, 1u)) {
        return 0;
    }
    if (m->chipset.dsk_pt != pt_before) {
        uint16_t word = 0xEEEEu;
        int present = 0;

        if (t->moves >= TRACE_MAX) {
            return 0;
        }
        if (write_mode) {
            (void)am_chipset_disk_output(&m->chipset, &word, &present);
        } else {
            word = peek(m, pt_before);
            present = 1;
        }
        t->move_cck[t->moves] = m->timing.cck;
        t->move_hpos[t->moves] = hpos_entered;
        t->move_addr[t->moves] = pt_before;
        t->move_word[t->moves] = word;
        t->move_drained[t->moves] = (uint8_t)(present != 0);
        t->moves++;
    }
    if ((m->chipset.intreq & INT_DSKBLK) != 0u && blk_before == 0u) {
        if (t->blks >= TRACE_MAX) {
            return 0;
        }
        t->blk_cck[t->blks++] = m->timing.cck;
    }
    if ((m->chipset.intreq & INT_DSKSYN) != 0u && syn_before == 0u) {
        /* Never expected to fire: DSKSYN is the drive boundary's, not
         * the engine's. Counted anyway, and asserted zero. */
        t->syns_in_cck++;
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_DSKSYN);
    }
    return 1;
}

/*
 * The feed itself, with the DSKSYN edge sampled where it happens.
 * A handler that always clears in time, so the NEXT raise is an edge
 * again - test_audio_dma's own `clear_ir` idiom, applied at the
 * boundary instead of at the colour clock.
 */
static int feed(am_machine_t *m, dsk_trace_t *t, uint16_t word)
{
    uint8_t before = (uint8_t)((m->chipset.intreq & INT_DSKSYN) != 0u);

    if (am_chipset_disk_input(&m->chipset, word) != AM_OK) {
        return 0;
    }
    if ((m->chipset.intreq & INT_DSKSYN) != 0u && before == 0u) {
        if (t->syns >= TRACE_MAX) {
            return 0;
        }
        t->syn_cck[t->syns++] = m->timing.cck;
        chip_write(m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_DSKSYN);
    }
    return 1;
}

static int run_cck(am_machine_t *m, dsk_trace_t *t, uint32_t cck, int write_mode)
{
    uint32_t i;

    for (i = 0u; i < cck; i++) {
        if (!dsk_step(m, t, write_mode)) {
            return 0;
        }
    }
    return 1;
}

/*
 * "The next word arrives from the selected drive" (ADR-0031 D2), then
 * time runs until the controller's next fixed slot has been entered.
 * The feed is deliberately NOT aligned to the slot: the input path is
 * ungated (M-6) and the slot is where the TRANSFER happens.
 */
static int feed_and_run_to_slot(am_machine_t *m, dsk_trace_t *t, uint16_t word)
{
    uint32_t guard = 2u * LINE_CCK;

    if (!feed(m, t, word)) {
        return 0;
    }
    while (guard-- > 0u) {
        uint16_t hpos_entered = (uint16_t)((m->timing.cck + 1u) % LINE_CCK);

        if (!dsk_step(m, t, 0)) {
            return 0;
        }
        if (is_disk_slot(hpos_entered)) {
            return 1;
        }
    }
    return 0;
}

/* Runs until the next fixed slot has been entered, feeding nothing. */
static int run_to_slot(am_machine_t *m, dsk_trace_t *t, int write_mode)
{
    uint32_t guard = 2u * LINE_CCK;

    while (guard-- > 0u) {
        uint16_t hpos_entered = (uint16_t)((m->timing.cck + 1u) % LINE_CCK);

        if (!dsk_step(m, t, write_mode)) {
            return 0;
        }
        if (is_disk_slot(hpos_entered)) {
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ *
 * State equality and wiring (ADR-0015 D8), copied field for field the
 * way every whole-machine suite in this project copies them. This is
 * the THIRTEENTH such implementation, and the chipset memcmp covers all
 * TEN of R0416's new fields for nothing - which is exactly why ADR-0031
 * D1 kept every one of them a scalar and refused a storage back-pointer
 * for the fifth time.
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

/* am_machine_t carries a megabyte of storage, so the suite keeps its
 * instances in static storage rather than on the stack. */
static am_machine_t g_m;
static am_machine_t g_a;
static am_machine_t g_b;
static dsk_trace_t g_t;

/* ================================================================== *
 * GROUP 1 - the registers: the SEVEN new selects in the ONE decode
 *           table, the composing pointer, DSKBYTR's live composition
 *           (DMAON's three-way AND asserted bit by bit) and DSKDATR
 * ================================================================== */
static void test_group1_registers(void)
{
    static const struct { uint16_t offset; uint8_t select; uint8_t cls; const char *name; }
    k_rows[] = {
        { 0x0008u, (uint8_t)AM_CHIPSET_CUSTOM_DSKDATR,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ,        "DSKDATR" },
        { 0x001Au, (uint8_t)AM_CHIPSET_CUSTOM_DSKBYTR,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT, "DSKBYTR" },
        { 0x0020u, (uint8_t)AM_CHIPSET_CUSTOM_DSKPTH,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE,       "DSKPTH"  },
        { 0x0022u, (uint8_t)AM_CHIPSET_CUSTOM_DSKPTL,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE,       "DSKPTL"  },
        { 0x0024u, (uint8_t)AM_CHIPSET_CUSTOM_DSKLEN,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE,       "DSKLEN"  },
        { 0x0026u, (uint8_t)AM_CHIPSET_CUSTOM_DSKDAT,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE,       "DSKDAT"  },
        { 0x007Eu, (uint8_t)AM_CHIPSET_CUSTOM_DSKSYNC,
          (uint8_t)AM_CHIPSET_CUSTOM_CLASS_WRITE,       "DSKSYNC" }
    };
    unsigned i;
    int all_rows = 1;
    int all_placeholder = 1;
    uint16_t bytr;

    printf("test_group1_registers\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);

    /* The seven rows, select AND class, straight out of the one table. */
    for (i = 0u; i < sizeof(k_rows) / sizeof(k_rows[0]); i++) {
        uint8_t sel = 0xFFu;
        uint8_t cls = 0xFFu;

        if (am_chipset_custom_decode(k_rows[i].offset, &sel, &cls) != AM_OK
                || sel != k_rows[i].select || cls != k_rows[i].cls) {
            all_rows = 0;
        }
    }
    CHECK(all_rows,
          "all SEVEN new offsets decode to their own select AND class in the ONE "
          "decode table - node0060's address column, transcribed");

    /* The five write-only addresses keep the window's placeholder on a
     * read: direction is part of the decode (H-M2 applied to
     * direction). */
    if (bus_read16(&g_m, REG_DSKPTH) != 0x0000u
            || bus_read16(&g_m, REG_DSKPTL) != 0x0000u
            || bus_read16(&g_m, REG_DSKLEN) != 0x0000u
            || bus_read16(&g_m, REG_DSKDAT) != 0x0000u
            || bus_read16(&g_m, REG_DSKSYNC) != 0x0000u) {
        all_placeholder = 0;
    }
    CHECK(all_placeholder,
          "the five WRITE-ONLY addresses read the window's placeholder $0000 - a read "
          "of a write-only select is not a register access at all");

    /* The composing pointer, BPLxPT's shape for the fifth time. */
    CHECK(bus_write16(&g_m, REG_DSKPTH, 0x0007u) == AM_OK
              && bus_write16(&g_m, REG_DSKPTL, 0x1234u) == AM_OK
              && g_m.chipset.dsk_pt == 0x00071234u,
          "DSKPTH/DSKPTL compose an 18-bit pointer - H bits 18:16, L bits 15:1 (F-DK1, "
          "the BPLxPT shape)");
    CHECK(bus_write16(&g_m, REG_DSKPTL, 0x4321u) == AM_OK
              && g_m.chipset.dsk_pt == 0x00074320u,
          "and neither half disturbs the other's bits, with bit 0 forced 0 - which is "
          "what lets the manual's own long-word pointer idiom work unchanged");

    /* DSKDATR: node0060's ER address, CC-27's modelled divergence. */
    CHECK(bus_write16(&g_m, REG_DSKDAT, 0xBEEFu) == AM_OK
              && g_m.chipset.dsk_dat == 0xBEEFu
              && bus_read16(&g_m, REG_DSKDATR) == 0xBEEFu,
          "DSKDAT $026 stores the buffer and DSKDATR $008 reads it back - CC-27, a "
          "MODELLED DIVERGENCE from node0060's own ER legend (the source says the "
          "address exists for Agnus's DMA timing and is DMA-only; it does not say what "
          "a CPU read returns, and the model returns the buffer the address names "
          "rather than inventing bus noise)");
    CHECK(bus_write16(&g_m, REG_DSKDATR, 0x1111u) == AM_OK
              && g_m.chipset.dsk_dat == 0xBEEFu,
          "and a WRITE to $008 vanishes into the window's placeholder - the ER address "
          "is a read select, and direction is decoded, not coerced");

    /* DSKSYNC stores. */
    CHECK(bus_write16(&g_m, REG_DSKSYNC, SYNC_MARK) == AM_OK
              && g_m.chipset.dsk_sync == SYNC_MARK,
          "DSKSYNC $07E stores the pattern - node0195's own $4489 magic MFM sync mark");

    /* DSKBYTR's live composition, bit by bit (node0193's Table 8-7). */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);   /* clear everything */
    bytr = bus_read16(&g_m, REG_DSKBYTR);
    CHECK(bytr == 0x0000u,
          "DSKBYTR on a quiet controller composes to $0000 - every named field false "
          "and bits 11-8 rendered 0 (node0193: \"Currently unused; don't depend on "
          "read value\")");

    /* DMAON is the THREE-WAY AND, SRC-7 - node0193's own Table 8-7
     * ("All the various DMA bits must be true. This means the DMAEN bit
     * in DSKLEN, and the DSKEN & DMAEN bits in DMACON") over node0030's
     * two-way appendix gloss. Asserted by walking all three bits. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_DMAEN);
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DMAON) == 0u,
          "*** SRC-7: DSKLEN.DMAEN alone does NOT set DMAON");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DSKEN));
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DMAON) == 0u,
          "*** SRC-7: DSKLEN.DMAEN + DMACON.DSKEN still does NOT set DMAON - this is "
          "the bit node0030's appendix gloss omits, and the chapter table wins");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN));
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DMAON) != 0u,
          "*** SRC-7: all THREE together set DMAON - \"All the various DMA bits must "
          "be true\" (node0193, Table 8-7)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_DMAEN); /* clear DMAEN */
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DMAON) == 0u,
          "*** SRC-7: and clearing DMACON.DMAEN drops DMAON live - the composed bit "
          "tracks a live three-way AND, it is not a latch");

    /* DISKWRITE mirrors DSKLEN bit 14. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_WRITE);
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DISKWRITE) != 0u,
          "DISKWRITE is DSKLEN bit 14, read back live (node0193: \"The disk write bit "
          "(in DSKLEN) is enabled\")");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, 0x0000u);
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_DISKWRITE) == 0u,
          "and it drops with the register bit");

    /* The byte lanes: the R0407 lane rule applies to the new addresses
     * unchanged, and a byte read of DSKBYTR still carries the read
     * effect - one select through the window's own address mask. */
    CHECK(compose(&g_m) == AM_OK && (park_the_copper(&g_m), 1)
              && am_chipset_disk_input(&g_m.chipset, 0x00A5u) == AM_OK
              && bus_read8(&g_m, REG_DSKBYTR + 1u) == 0xA5u,
          "a BYTE read of $DFF01B returns DSKBYTR's low lane - the R0407 lane rule, "
          "unchanged by this release");
    CHECK((g_m.chipset.dsk_byt == 0u),
          "*** and the byte read carried the READ EFFECT: one access, one clear "
          "(the STROBE's determinate-count shape, applied to a register that also has "
          "a value)");
}

/* ================================================================== *
 * GROUP 2 - THE ARMING INTERLOCK, node0192's five steps asserted
 *           literally, plus BOTH re-arming assertions (B-10)
 * ================================================================== */
static void test_group2_the_interlock(void)
{
    printf("test_group2_the_interlock\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);

    /* Step 1 alone. */
    enable_disk_dma(&g_m);
    CHECK(g_m.chipset.dsk_active == 0u && g_m.chipset.dsk_lencnt == 0u,
          "step 1 alone - DMACON.DSKEN and DMAEN on - arms NOTHING: the interlock is "
          "in DSKLEN, not in DMACON (node0192)");

    /* Step 2. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_WRITE);
    CHECK(g_m.chipset.dsk_active == 0u && g_m.chipset.dsk_len == DSKLEN_WRITE,
          "step 2 - DSKLEN := $4000 - stores the word and leaves the controller "
          "disarmed (\"thereby forcing the DMA for the disk to be turned off\")");

    /* Step 3: ONE write with DMAEN. Not enough. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 8u));
    CHECK(g_m.chipset.dsk_active == 0u,
          "*** step 3 - ONE DSKLEN write with DMAEN does NOT start the DMA: \"the "
          "DMAEN bit in the DSKLEN register must be turned on twice in order to "
          "actually enable the disk DMA hardware\" (node0192)");

    /* Step 4: the second consecutive DMAEN write. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 8u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 8u,
          "*** step 4 - the SECOND consecutive DMAEN write starts it, and LENGTH "
          "(bits 13-0) is latched into the working counter");

    /* Any bit-15-clear write disarms AND stops. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_WRITE);
    CHECK(g_m.chipset.dsk_active == 0u && g_m.chipset.dsk_synced == 0u,
          "step 5 - DSKLEN := $4000 - disarms and stops the transfer, and dsk_synced "
          "clears with dsk_active (ADR-0031 D1: they are cleared together, always)");

    /* The interlock's memory is dsk_len bit 15 tested BEFORE the store:
     * two writes separated by a bit-15-clear write do NOT arm. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 4u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 4u));
    CHECK(g_m.chipset.dsk_active == 0u,
          "*** and the two DMAEN writes must be CONSECUTIVE - a bit-15-clear write "
          "between them resets the interlock, because its whole memory is dsk_len "
          "bit 15 tested BEFORE the new value is stored (ADR-0031 D1)");

    /* The full $4000/value/value sequence, walked by the helper. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 3u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 3u,
          "the manual's own $4000 / value / value sequence starts the DMA, step for "
          "step (node0192's five steps, walked mechanically)");

    /* B-10, BOTH re-arming assertions, stated as the mechanism behaves.
     * After a completed transfer dsk_len still has bit 15 set, because
     * step 5 is the PROGRAM's and the model does not do it for them. */
    set_pointer(&g_m, READ_BUF);
    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x1111u)
              && feed_and_run_to_slot(&g_m, &g_t, 0x2222u)
              && feed_and_run_to_slot(&g_m, &g_t, 0x3333u)
              && g_t.blks == 1u && g_m.chipset.dsk_active == 0u,
          "three words transfer and DSKBLK fires at lencnt 0, leaving the controller "
          "inactive");
    CHECK((g_m.chipset.dsk_len & DSKLEN_DMAEN) != 0u,
          "*** after completion dsk_len STILL has bit 15 set - completion is the "
          "hardware's, step 5's $4000 is the PROGRAM's, and the model does not do it "
          "for them (ADR-0031 D3, m-17)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 2u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 2u,
          "*** so ONE further bit-15 write re-arms - the interlock is satisfied by the "
          "surviving previous write (B-10's first assertion)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)DSKLEN_WRITE);   /* step 5 */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 2u));
    CHECK(g_m.chipset.dsk_active == 0u,
          "*** but AFTER the program's step-5 $4000 the FULL PAIR is needed again "
          "(B-10's second assertion) - which is exactly why the manual prescribes it");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKLEN, (uint16_t)(DSKLEN_DMAEN | 2u));
    CHECK(g_m.chipset.dsk_active == 1u, "and the second write of the pair starts it");

    /* One spelling for CPU and Copper: the offset entry point arms
     * identically (ADR-0031 D6). */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    enable_disk_dma(&g_m);
    (void)am_chipset_custom_write_offset(&g_m.chipset, OFF_DSKLEN, (uint16_t)DSKLEN_WRITE);
    (void)am_chipset_custom_write_offset(&g_m.chipset, OFF_DSKLEN,
                                         (uint16_t)(DSKLEN_DMAEN | 5u));
    (void)am_chipset_custom_write_offset(&g_m.chipset, OFF_DSKLEN,
                                         (uint16_t)(DSKLEN_DMAEN | 5u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 5u,
          "the COPPER's own write path arms by exactly the same rule - ONE spelling of "
          "the interlock for both writers (ADR-0031 D6)");
    (void)am_chipset_custom_write_offset(&g_m.chipset, OFF_DSKPTH, 0x0000u);
    (void)am_chipset_custom_write_offset(&g_m.chipset, OFF_DSKPTL,
                                         (uint16_t)(READ_BUF & 0xFFFEu));
    CHECK(g_m.chipset.dsk_pt == READ_BUF,
          "and a Copper MOVE composes the pointer through the same two halves");
}

/* ================================================================== *
 * GROUP 3 - read DMA end to end, on the grid, plus the absent-drive
 *           posture this release actually ships with
 * ================================================================== */
static void test_group3_read_dma(void)
{
    static const uint16_t k_words[6] = {
        0x0123u, 0x4567u, 0x89ABu, 0xCDEFu, 0xF00Du, 0xBEADu
    };
    unsigned i;
    int all_on_grid = 1;
    int all_landed = 1;
    int all_distinct_slots = 1;
    uint32_t before_cck;

    printf("test_group3_read_dma\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 8u; i++) {
        put(&g_m, READ_BUF + 2u * i, 0x0000u);
    }
    set_pointer(&g_m, READ_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 6u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 6u,
          "armed for six words at $4000 in chip RAM");

    trace_reset(&g_t);
    for (i = 0u; i < 6u; i++) {
        if (!feed_and_run_to_slot(&g_m, &g_t, k_words[i])) {
            all_landed = 0;
            break;
        }
    }
    CHECK(all_landed && g_t.moves == 6u,
          "*** six words fed at the drive boundary become SIX transfers - one per "
          "arriving word, no more and no fewer");

    for (i = 0u; i < g_t.moves; i++) {
        if (!grid_says_disk(g_t.move_hpos[i]) || !is_disk_slot(g_t.move_hpos[i])) {
            all_on_grid = 0;
        }
        if (g_t.move_addr[i] != READ_BUF + 2u * i) {
            all_landed = 0;
        }
        if (g_t.move_word[i] != k_words[i]) {
            all_landed = 0;
        }
        if (i > 0u && g_t.move_cck[i] == g_t.move_cck[i - 1u]) {
            all_distinct_slots = 0;
        }
    }
    CHECK(all_on_grid,
          "*** and every one of them happened at a position R0395's FROZEN "
          "am_chipset_slot_class calls AM_SLOT_CLASS_DISK ($07/$09/$0B - R0414's "
          "corrected anchors, their first consumer)");
    CHECK(all_distinct_slots, "one word per slot - never two in one colour clock");
    CHECK(all_landed,
          "*** each word landed at the pointer's own address, in order, byte-exact - "
          "the model's FIRST memory-WRITING DMA channel (ADR-0031 D9)");
    CHECK(g_m.chipset.dsk_pt == ((READ_BUF + 12u) & PT_MASK),
          "the pointer advanced by 2 per word, masked to bits 18:1 (node0192: \"After "
          "each transfer occurs, the value of the pointer is incremented\")");
    CHECK(g_t.blks == 1u && g_t.blk_cck[0] == g_t.move_cck[5],
          "*** DSKBLK (INTREQ bit 1) fired EXACTLY at lencnt 0 - in the same colour "
          "clock as the last word's transfer, not before and not after (node0031)");
    CHECK(g_m.chipset.dsk_active == 0u && g_m.chipset.dsk_synced == 0u
              && g_m.chipset.dsk_lencnt == 0u,
          "and the controller cleared active and synced with it (\"When the length "
          "value counts down to 0, the transfer stops\")");

    /* The absent-drive posture, F-DK7 - the release's own shipping
     * posture, asserted rather than assumed. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    /*
     * A REPAIR RECORDED RATHER THAN QUIETLY MADE. This line was absent
     * when the group was first written, and the DSKBYTR assertion below
     * failed - correctly. On a freshly reset machine DSKSYNC and the
     * data buffer are BOTH zero, so WORDEQUAL's comparison is 0 == 0
     * and the bit reads TRUE with no drive and no data anywhere near
     * the machine. That is the comparator's own answer and not a
     * special case, so it is asserted here rather than engineered
     * around; the scenario then does what every real program does and
     * writes a sync pattern first (node0195: "Typically the DSKSYNC
     * will be set to the magic MFM sync mark value, $4489").
     */
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) != 0u,
          "on a RESET machine WORDEQUAL reads TRUE - DSKSYNC and the buffer are both "
          "zero, so the comparator's answer is 0 == 0. Asserted rather than "
          "engineered around: it is the model's own rule applied to the reset state, "
          "and a future reader should not 'fix' it");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    set_pointer(&g_m, READ_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 4u));
    trace_reset(&g_t);
    before_cck = g_m.timing.cck;
    CHECK(run_cck(&g_m, &g_t, 3u * LINE_CCK, 0)
              && g_t.moves == 0u && g_t.blks == 0u
              && g_m.chipset.dsk_lencnt == 4u && g_m.chipset.dsk_active == 1u,
          "*** THE ABSENT-DRIVE POSTURE: armed, enabled, and left running for three "
          "whole PAL lines with no drive attached, the controller transfers NOTHING "
          "and raises NOTHING - it waits indefinitely (F-DK7: no medium, no data)");
    CHECK(bus_read16(&g_m, REG_DSKBYTR) == BYTR_DMAON,
          "and DSKBYTR stays EMPTY apart from DMAON - no byte ever arrived");
    CHECK(g_m.timing.cck > before_cck,
          "while machine time ran normally throughout - the disk slots are odd and "
          "below the DDF clamp, so an idle disk channel denies nobody");
}

/* ================================================================== *
 * GROUP 4 - WORDSYNC: THE GATE OPENS ONCE. Discard until the first
 *           match, start with the FOLLOWING word, and thereafter
 *           transfer EVERY word - a later match included, because
 *           "resync" is word-framing alignment and not a re-closing of
 *           the gate (R0476, ADR-0031 Amendment A2). DSKSYN stays
 *           INDEPENDENT of WORDSYNC throughout.
 *
 *           This banner used to end "resync at every later match",
 *           which read as the repealed rule.
 * ================================================================== */
static void test_group4_wordsync(void)
{
    printf("test_group4_wordsync\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    set_pointer(&g_m, READ_BUF);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    CHECK((g_m.chipset.adkcon & ADK_WORDSYNC) != 0u,
          "ADKCON.WORDSYNC set - the FIRST disk bit of ADKCON this model consumes "
          "(node0194's Table 8-8; the rest stay stored-not-consumed)");
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 4u));

    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0xAAAAu)
              && feed_and_run_to_slot(&g_m, &g_t, 0x5555u)
              && g_t.moves == 0u && g_m.chipset.dsk_lencnt == 4u,
          "*** with WORDSYNC on and no match yet, arriving words are DISCARDED: \"no "
          "data is transferred until a word is found in the input stream that matches "
          "the word in the DSKSYNC register\" (node0195)");
    CHECK(g_m.chipset.dsk_synced == 0u && g_t.syns == 0u,
          "and nothing has synced - no match has been seen");

    CHECK(feed_and_run_to_slot(&g_m, &g_t, SYNC_MARK)
              && g_t.moves == 0u && g_m.chipset.dsk_synced == 1u && g_t.syns == 1u,
          "*** the MATCHING word itself is not transferred - it is the sync marker, "
          "and it fires DSKSYN (INTREQ bit 12)");
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x1234u)
              && g_t.moves == 1u && g_t.move_word[0] == 0x1234u,
          "*** \"On read, DMA will start with the following word from the disk\" "
          "(node0195) - the word AFTER the match is the first one transferred");
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x5678u)
              && g_t.moves == 2u && g_t.move_word[1] == 0x5678u,
          "and the stream continues transferring once synced");

    /* "During disk read DMA, the controller will resync every time the
     * word match is found." */
    CHECK(feed_and_run_to_slot(&g_m, &g_t, SYNC_MARK)
              && g_t.moves == 3u && g_t.move_word[2] == SYNC_MARK
              && g_m.chipset.dsk_synced == 1u && g_t.syns == 2u,
          "*** R0476 (ADR-0031 A2) - a mid-stream SECOND $4489 IS TRANSFERRED, and it "
          "still fires DSKSYN. The gate opens ONCE; \"resync\" is word-framing "
          "alignment, and node0195 never says a matching word is not transferred. "
          "THIS ASSERTION USED TO CLAIM THE OPPOSITE: node0192 refutes it one node "
          "away - \"read an entire track into a buffer and then SEARCH for the "
          "sector(s) that you want\" is the manual's RECOMMENDED method, and a search "
          "finds headers BY their $4489 marks, so a controller stripping them all "
          "would make it impossible");
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x9ABCu)
              && g_t.moves == 4u && g_t.move_word[3] == 0x9ABCu,
          "and the word after that match transfers too - an unbroken stream once the "
          "gate is open");
    CHECK(g_t.syns_in_cck == 0u,
          "*** and NOT ONE of those DSKSYN raises happened inside a colour clock - "
          "every one came from the drive boundary, which runs OUTSIDE "
          "am_chipset_tick. That is why am_chipset_disk_input re-derives the presented "
          "level itself instead of folding into the tick's `changed` flag");

    /* The independence, F-DK4 / node0195's own last sentence. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    set_pointer(&g_m, READ_BUF);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    CHECK((g_m.chipset.adkcon & ADK_WORDSYNC) == 0u, "with WORDSYNC OFF this time");
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 4u));
    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x1111u) && g_t.moves == 1u,
          "with WORDSYNC off, a non-matching word transfers immediately - nothing is "
          "discarded");
    CHECK(feed_and_run_to_slot(&g_m, &g_t, SYNC_MARK)
              && g_t.syns == 1u && g_t.moves == 2u && g_t.move_word[1] == SYNC_MARK,
          "*** and the matching word STILL fires DSKSYN while ALSO transferring: \"The "
          "DSKSYNC bit in INTREQ is independent of the WORDSYNC enable\" (node0195) - "
          "the interrupt is independent, the DISCARDING is not");
}

/* ================================================================== *
 * GROUP 5 - DSKBYTR: the first register in this model with BOTH a
 *           readable value and a read side effect
 * ================================================================== */
static void test_group5_dskbytr(void)
{
    uint16_t first;
    uint16_t second;

    printf("test_group5_dskbytr\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);

    CHECK(am_chipset_disk_input(&g_m.chipset, 0x12A7u) == AM_OK
              && g_m.chipset.dsk_byt == 1u && g_m.chipset.dsk_bytdata == 0xA7u,
          "an arriving word sets DSKBYT and loads DATA with its LOW byte - CC-25, the "
          "convention: the feed is WORD-granular (the DMA quantum) and DSKBYTR "
          "presents the last word's low byte, because modelling byte granularity "
          "would need a bit clock this release does not have");

    first = bus_read16(&g_m, REG_DSKBYTR);
    second = bus_read16(&g_m, REG_DSKBYTR);
    CHECK((first & BYTR_DSKBYT) != 0u && (first & 0x00FFu) == 0xA7u,
          "the first read reports DSKBYT set and the byte in DATA (node0193: \"As each "
          "byte is received into the register, the DSKBYT bit is set true\")");
    CHECK((second & BYTR_DSKBYT) == 0u && (second & 0x00FFu) == 0xA7u,
          "*** and the READ CLEARED IT - \"DSKBYT is cleared when the DSKBYTR register "
          "is read\" (node0193) - while DATA is untouched: the effect is on the flag, "
          "not on the buffer");
    CHECK(g_m.chipset.dsk_byt == 0u,
          "*** the side effect reached the chipset through memory's CONST read path - "
          "a dedicated non-const chipset entry called from it, the R0411 COPJMP "
          "precedent, with am_chipset_custom_read's own const contract left intact");

    /* WORDEQUAL is true only while the input stream matches. */
    CHECK(am_chipset_disk_input(&g_m.chipset, SYNC_MARK) == AM_OK
              && (bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) != 0u,
          "WORDEQUAL is true when the last fed word equals DSKSYNC (node0193: "
          "\"Indicates the DSKSYNC register equals the disk input stream\")");
    CHECK(am_chipset_disk_input(&g_m.chipset, 0x4488u) == AM_OK
              && (bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) == 0u,
          "and false as soon as a different word arrives");
    CHECK((bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) == 0u
              && am_chipset_disk_input(&g_m.chipset, SYNC_MARK) == AM_OK
              && (bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) != 0u
              && (bus_read16(&g_m, REG_DSKBYTR) & BYTR_WORDEQUAL) != 0u,
          "*** M-8, DISCLOSED: this model renders WORDEQUAL STABLE BETWEEN FEEDS, "
          "where the hardware's is deliberately brief (\"as little as two "
          "microseconds\", node0193). Guest code could poll it reliably here and fail "
          "on hardware; the divergence is on the record, not hidden");

    /* CC-26, the overrun: the single-word buffer overwrites. */
    CHECK(am_chipset_disk_input(&g_m.chipset, 0x1111u) == AM_OK
              && am_chipset_disk_input(&g_m.chipset, 0x2222u) == AM_OK
              && g_m.chipset.dsk_dat == 0x2222u,
          "*** CC-26, DISCLOSED: a word arriving before the buffered one has moved "
          "OVERWRITES it - a single-word buffer, and the earlier word is LOST");
}

/* ================================================================== *
 * GROUP 6 - write DMA: RAM to the drive boundary's output side
 * ================================================================== */
static void test_group6_write_dma(void)
{
    static const uint16_t k_words[4] = { 0xDEADu, 0xBEEFu, 0xCAFEu, 0xBABEu };
    unsigned i;
    int all_out = 1;
    int all_on_grid = 1;

    printf("test_group6_write_dma\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        put(&g_m, WRITE_BUF + 2u * i, k_words[i]);
    }
    set_pointer(&g_m, WRITE_BUF);
    enable_disk_dma(&g_m);
    /* WORDSYNC on, deliberately: it must not gate a write (ADR-0031 D4). */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | DSKLEN_WRITE | 4u));
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 4u
              && (g_m.chipset.dsk_len & DSKLEN_WRITE) != 0u,
          "armed for four words in the WRITE direction (node0192's Table 8-6 bit 14: "
          "\"Disk write (RAM -> disk if 1)\")");

    trace_reset(&g_t);
    for (i = 0u; i < 4u; i++) {
        if (!run_to_slot(&g_m, &g_t, 1)) {
            all_out = 0;
            break;
        }
    }
    CHECK(all_out && g_t.moves == 4u,
          "*** four fixed slots carry four words out - and NOTHING was fed at the "
          "input side, so WORDSYNC did not gate the write (ADR-0031 D4)");
    for (i = 0u; i < g_t.moves; i++) {
        if (g_t.move_addr[i] != WRITE_BUF + 2u * i) {
            all_out = 0;
        }
        if (!grid_says_disk(g_t.move_hpos[i])) {
            all_on_grid = 0;
        }
    }
    CHECK(all_out,
          "*** and each of them read from the pointer's own address, in order - "
          "RE-DERIVED AT R0464 (ADR-0031 Amendment A1, A1.2 item 6): a write slot now "
          "FETCHES INTO THE THREE-WORD FIFO, capped by the room in it and by the "
          "remaining length, where the ratified slot loaded a one-word buffer for the "
          "drive to pop. The addresses, their order and the grid are unchanged; the "
          "DELIVERY is what moved, and it is asserted below");
    CHECK(all_on_grid, "and every one of them at a DISK slot of the frozen grid");
    CHECK(g_m.chipset.dsk_pt == ((WRITE_BUF + 8u) & PT_MASK),
          "and the pointer advanced identically");

    /*
     * RE-DERIVED AT R0464 - BY BEHAVIOUR, not by weakening, and this is
     * the assertion the amendment actually changes. The ratified drive
     * POPPED a word at every slot, so the trace's own per-slot drain WAS
     * the delivery and DSKBLK fell in the same colour clock as the
     * fourth one. Under A1 the CONTROLLER shifts words out on its own
     * 112-CCK clock: delivery is sampled AT THE BOUNDARY, and DSKBLK
     * falls one period after the last take. The claim is unchanged -
     * the same four words, in order, word-exact, exactly one DSKBLK -
     * so the transfer is run again on a fresh machine and watched the
     * way a drive watches it.
     */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes for the delivery assertion");
    park_the_copper(&g_m);
    for (i = 0u; i < 4u; i++) {
        put(&g_m, WRITE_BUF + 2u * i, k_words[i]);
    }
    set_pointer(&g_m, WRITE_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | DSKLEN_WRITE | 4u));
    {
        uint16_t seen[4];
        unsigned takes = 0u;
        uint16_t prev = 0u;
        int prev_present = 0;
        uint32_t last_take_cck = 0u;
        uint32_t blk_cck = 0u;
        int blk = 0;
        int in_order = 1;
        uint32_t step;

        for (step = 0u; step < 8u * LINE_CCK; step++) {
            uint16_t word = 0u;
            int present = 0;

            if (!elapse(&g_m, 1u)) {
                break;
            }
            /* A query, so sampling it every colour clock consumes
             * nothing. Consecutive words differ, so a new value is a
             * new take. */
            (void)am_chipset_disk_output(&g_m.chipset, &word, &present);
            if (present && (!prev_present || word != prev)) {
                if (takes < 4u) {
                    seen[takes] = word;
                }
                takes++;
                last_take_cck = g_m.timing.cck;
            }
            prev = word;
            prev_present = present;
            if ((g_m.chipset.intreq & INT_DSKBLK) != 0u) {
                blk = 1;
                blk_cck = g_m.timing.cck;
                break;
            }
        }
        for (i = 0u; i < 4u && i < takes; i++) {
            if (seen[i] != k_words[i]) {
                in_order = 0;
            }
        }
        CHECK(takes == 4u && in_order,
              "*** each word reached am_chipset_disk_output word-exact and in order - "
              "the drive boundary's symmetric half (ADR-0031 D2/D4), now a QUERY that "
              "PRESENTS each word for one serializer period instead of handing it over "
              "once");
        CHECK(blk && (blk_cck - last_take_cck) == 112u && g_m.chipset.dsk_active == 0u,
              "*** DSKBLK still ends the write - but ONE SERIALIZER PERIOD (112 CCK) "
              "AFTER THE LAST TAKE, where the ratified engine raised it in the same "
              "colour clock as the fourth slot. A1.8 item 4's convention, so that the "
              "last word is on the disk before software learns the write is done; "
              "WinUAE dissents by that one period and vAmiga by more");
    }
}

/* ================================================================== *
 * GROUP 7 - THE DISCLOSURE TESTS. The two documented hardware bugs are
 *           RECORDED, NOT MODELED (ADR-0031 D5), and these assertions
 *           exist so the divergence stays visible in the test output
 *           rather than only in a document.
 * ================================================================== */
static void test_group7_the_recorded_bugs(void)
{
    static const uint16_t k_words[5] = {
        0xFFFFu, 0x8001u, 0x0007u, 0xA5A5u, 0x5A5Au
    };
    unsigned i;
    int exact = 1;

    printf("test_group7_the_recorded_bugs\n");

    /* BUG 1: "There is a hardware bug that causes the last three bits
     * of data sent to the disk to be lost" (node0192). NOT MODELED -
     * CC-25's boundary is word-granular and no bit-level stream exists
     * to drop three bits from. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    for (i = 0u; i < 5u; i++) {
        put(&g_m, WRITE_BUF + 2u * i, k_words[i]);
    }
    set_pointer(&g_m, WRITE_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | DSKLEN_WRITE | 5u));
    /*
     * RE-DERIVED AT R0464, for the same reason group 6's delivery
     * assertion was: the words leave for the drive at the SERIALIZER's
     * boundaries now, not at the slots, so the disclosure is asserted
     * where the data actually leaves - which is also where hardware
     * would drop the three bits it drops. The disclosure itself is
     * untouched, and so is every word compared.
     *
     * (The Gate 1 specification names groups 3, 6 and 9 for
     * re-derivation. This group's write case needed it too, because it
     * shares the ratified per-slot drain; recorded here rather than
     * silently corrected.)
     */
    trace_reset(&g_t);
    {
        uint16_t seen[5];
        unsigned takes = 0u;
        uint16_t prev = 0u;
        int prev_present = 0;
        uint32_t step;

        for (step = 0u; step < 10u * LINE_CCK; step++) {
            uint16_t word = 0u;
            int present = 0;

            if (!elapse(&g_m, 1u)) {
                exact = 0;
                break;
            }
            (void)am_chipset_disk_output(&g_m.chipset, &word, &present);
            if (present && (!prev_present || word != prev)) {
                if (takes < 5u) {
                    seen[takes] = word;
                }
                takes++;
            }
            prev = word;
            prev_present = present;
            if ((g_m.chipset.intreq & INT_DSKBLK) != 0u) {
                break;
            }
        }
        for (i = 0u; i < 5u && i < takes; i++) {
            if (seen[i] != k_words[i]) {
                exact = 0;
            }
        }
        g_t.moves = takes;
        if (takes >= 5u) {
            g_t.move_word[4] = seen[4];
        }
    }
    CHECK(exact && g_t.moves == 5u
              && g_t.move_word[4] == k_words[4],
          "*** DISCLOSED (ADR-0031 D5, bug 1): node0192 documents that \"the last "
          "three bits of data sent to the disk\" are LOST on real hardware. This model "
          "delivers the last word WHOLE, all sixteen bits - the bug sits BELOW the "
          "model's granularity (CC-25 is word-granular; there is no bit-level stream "
          "to drop three bits from, so nothing is being invented and nothing can be "
          "dropped)");

    /* BUG 2: "the last word in a disk-read DMA operation may not come
     * in (that is, one less word may be read than you asked for)"
     * (node0192). NOT MODELED - it is NONDETERMINISTIC. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    set_pointer(&g_m, READ_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 5u));
    trace_reset(&g_t);
    exact = 1;
    for (i = 0u; i < 5u; i++) {
        if (!feed_and_run_to_slot(&g_m, &g_t, k_words[i])) {
            exact = 0;
        }
    }
    CHECK(exact && g_t.moves == 5u && g_m.chipset.dsk_lencnt == 0u,
          "*** DISCLOSED (ADR-0031 D5, bug 2): the model transfers EXACTLY LENGTH "
          "words. Real hardware may deliver one fewer - \"the last word in a disk-read "
          "DMA operation may not come in\" (node0192) - and modelling that would "
          "either fabricate an always-happens or break Reproducibility and the "
          "thirteen determinism memcmps");
    CHECK(g_t.blks == 1u,
          "*** and the OBSERVABLE the disclosure names: this model ALWAYS fires "
          "DSKBLK. On real hardware a lost final word means the length counter never "
          "reaches zero and DSKBLK NEVER FIRES - which is why disk software needs a "
          "timeout. Under priority 1 this is disclosure, not repair-by-omission");
}

/* ================================================================== *
 * GROUP 8 - the two interrupts through the R0407 backbone, and the
 *           free ordering against the audio engine
 * ================================================================== */
static void test_group8_interrupts(void)
{
    uint8_t level = 0xFFu;

    printf("test_group8_interrupts\n");

    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_DSKBLK | INT_DSKSYN
                          | INT_AUD(0)));

    /* DSKSYN, level 5. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    CHECK(am_chipset_disk_input(&g_m.chipset, SYNC_MARK) == AM_OK
              && (g_m.chipset.intreq & INT_DSKSYN) != 0u
              && am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 5u,
          "*** DSKSYN presents LEVEL 5 through the R0407 backbone - and the input path "
          "re-derived the level itself, because the drive boundary is called from "
          "outside am_chipset_tick (a new CALLER of ADR-0023 D3's second derivation "
          "point, not a third point)");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)INT_DSKSYN);
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 0u,
          "and clearing the latch drops the presented level back to none");

    /* DSKBLK, level 1, raised by the engine inside the tick. */
    set_pointer(&g_m, READ_BUF);
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 1u));
    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x0F0Fu)
              && (g_m.chipset.intreq & INT_DSKBLK) != 0u
              && am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 1u,
          "*** DSKBLK presents LEVEL 1, derived inside the SAME colour clock the "
          "engine raised it in - the disk stage runs while `changed` is still open, "
          "exactly as the audio stage does");

    /* Disjoint bits: a combined run asserts both. */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_INTENA,
               (uint16_t)(INT_SETCLR | INT_INTEN | INT_DSKBLK | INT_AUD(0)));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0LEN, 1u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0PER, 200u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0LCH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_AUD0LCL, 0x5000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_DSKEN | DMACON_AUD(0)));
    set_pointer(&g_m, READ_BUF);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 1u));
    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x7777u)
              && run_cck(&g_m, &g_t, 3u * LINE_CCK, 0),
          "a run with BOTH engines live completes");
    CHECK((g_m.chipset.intreq & INT_DSKBLK) != 0u
              && (g_m.chipset.intreq & INT_AUD(0)) != 0u,
          "*** both engines' interrupts are latched in the SAME INTREQ - disk bit 1 "
          "and audio bit 7, disjoint bits and disjoint state, which is exactly why "
          "ADR-0031 D7 states the aud_tick/dsk_tick order as FREE (Manifest Sec 16.4)");
    CHECK(am_chipset_ipl(&g_m.chipset, &level) == AM_OK && level == 4u,
          "and the presented level is the HIGHEST pending, audio's 4 over disk's 1 - "
          "the R0407 derivation, unchanged");
}

/* ================================================================== *
 * GROUP 9 - suspend/resume, the ungated input path, the inert
 *           DMACON.DSKEN writes, and DETERMINISM over a whole frame
 * ================================================================== */
static void test_group9_determinism_and_structure(void)
{
    uint32_t i;
    int stepped = 1;

    printf("test_group9_determinism_and_structure\n");

    /* THE UNGATED INPUT PATH (M-6), asserted with DMA entirely off. */
    CHECK(compose(&g_m) == AM_OK, "a machine composes");
    park_the_copper(&g_m);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    CHECK(g_m.chipset.dmacon == 0x0000u && g_m.chipset.dsk_active == 0u,
          "with DMACON at its reset value and the controller disarmed");
    CHECK(am_chipset_disk_input(&g_m.chipset, SYNC_MARK) == AM_OK
              && g_m.chipset.dsk_byt == 1u
              && (g_m.chipset.intreq & INT_DSKSYN) != 0u,
          "*** M-6, SOURCED: the INPUT path is NOT gated by arming or by DMACON - "
          "DSKBYT and DSKSYN fire with DMA entirely off, which is node0193's own "
          "stated use (\"DSKBYTR may be used to synchronize the processor to the disk "
          "rotation BEFORE issuing a read or write under DMA control\")");

    /* DMACON.DSKEN writes stay inert by the interlock - the claim
     * ADR-0031's Consequences makes about every EXISTING suite. */
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BPLEN | DMACON_COPEN
                          | DMACON_SPREN | DMACON_DSKEN));
    CHECK(g_m.chipset.dsk_active == 0u && g_m.chipset.dsk_lencnt == 0u,
          "*** and a DMACON write that turns EVERY channel on - the shape existing "
          "suites use - leaves the disk controller INERT, because the interlock lives "
          "in DSKLEN and nothing has written it twice");

    /* SUSPEND AND RESUME (B-3 / ADR-0031 D3). */
    CHECK(compose(&g_m) == AM_OK, "a fresh machine composes");
    park_the_copper(&g_m);
    set_pointer(&g_m, READ_BUF);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_ADKCON, (uint16_t)(ADK_SET | ADK_WORDSYNC));
    enable_disk_dma(&g_m);
    arm(&g_m, (uint16_t)(DSKLEN_DMAEN | 4u));
    trace_reset(&g_t);
    CHECK(feed_and_run_to_slot(&g_m, &g_t, SYNC_MARK)
              && feed_and_run_to_slot(&g_m, &g_t, 0x1010u)
              && g_t.moves == 1u && g_m.chipset.dsk_synced == 1u,
          "synced, and one word transferred");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_DSKEN);  /* clear */
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x2020u)
              && feed_and_run_to_slot(&g_m, &g_t, 0x3030u)
              && g_t.moves == 1u,
          "*** clearing DMACON.DSKEN mid-transfer SUSPENDS it: words stop moving to "
          "RAM (B-3 - node0193's DMAON is a live three-way AND and the transfer "
          "tracks it)");
    CHECK(g_m.chipset.dsk_active == 1u && g_m.chipset.dsk_lencnt == 3u
              && g_m.chipset.dsk_synced == 1u,
          "*** while the STATE HOLDS - active, the counter and dsk_synced all survive "
          "the suspend, because suspend does not touch dsk_active and synced clears "
          "only with it (ADR-0031 D3 / M-11)");
    CHECK(g_m.chipset.dsk_dat == 0x3030u && g_m.chipset.dsk_fifo_n == 0u,
          "*** DISCLOSED, RE-DERIVED AT R0464: the input path stayed LIVE through the "
          "suspend - dsk_dat holds the last word to arrive, and DSKBYT and WORDEQUAL "
          "followed it (M-6, unchanged and still the model's only ungated path) - while "
          "NEITHER word was ADMITTED to the FIFO. CC-26's one-word overrun is retired "
          "with the buffer it described; what stands in its place is that a word "
          "arriving while DMAEN or DSKEN is clear is simply lost");

    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DSKEN));
    CHECK(run_to_slot(&g_m, &g_t, 0) && g_t.moves == 1u,
          "*** M-11 CHANGED, and this is the assertion that carries it: re-setting the "
          "bit resumes the transfer and NOTHING MOVES, because neither of the words "
          "that arrived during the suspend was admitted. The ratified controller kept "
          "the LAST of them in its one-word buffer and moved it at this very slot; "
          "under A1 BOTH are lost. A changed behaviour, disclosed in A1.7 - not an "
          "assertion weakened to pass");
    CHECK(g_m.chipset.dsk_lencnt == 3u && g_m.chipset.dsk_fifo_n == 0u,
          "*** and the working counter still stands at THREE, because a read now counts "
          "its length at ADMISSION and nothing was admitted - queued words would have "
          "survived the suspend and moved here, but there were none");
    CHECK(feed_and_run_to_slot(&g_m, &g_t, 0x4040u) && g_t.moves == 2u
              && g_t.move_word[1] == 0x4040u
              && g_m.chipset.dsk_synced == 1u,
          "*** and the resumed transfer continues MID-STREAM without re-syncing - the "
          "first word to arrive after the bits return is admitted and moved, with "
          "dsk_synced surviving the suspend exactly as it did before (a stated choice "
          "no source makes)");

    /* DETERMINISM: two machines, one frame, every engine live. */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK,
          "two machines compose identically");
    CHECK(machine_wiring_is_sound(&g_a) && machine_wiring_is_sound(&g_b),
          "and both are soundly wired (ADR-0015 D8's predicate)");
    for (i = 0u; i < 8u; i++) {
        put(&g_a, WRITE_BUF + 2u * i, (uint16_t)(0xA000u + i));
        put(&g_b, WRITE_BUF + 2u * i, (uint16_t)(0xA000u + i));
    }
    park_the_copper(&g_a);
    park_the_copper(&g_b);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_DSKSYNC, SYNC_MARK);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_AUD0PER, 300u);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_AUD0PER, 300u);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_AUD0LEN, 4u);
    chip_write(&g_b, AM_CHIPSET_CUSTOM_AUD0LEN, 4u);
    chip_write(&g_a, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_DSKEN | DMACON_SPREN
                          | DMACON_COPEN | DMACON_AUD(0)));
    chip_write(&g_b, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_DSKEN | DMACON_SPREN
                          | DMACON_COPEN | DMACON_AUD(0)));
    set_pointer(&g_a, READ_BUF);
    set_pointer(&g_b, READ_BUF);
    arm(&g_a, (uint16_t)(DSKLEN_DMAEN | 16u));
    arm(&g_b, (uint16_t)(DSKLEN_DMAEN | 16u));
    CHECK(machine_state_equal(&g_a, &g_b),
          "and the two start in equal state, disk state included");

    for (i = 0u; i < (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL; i++) {
        if (i % 97u == 0u) {
            uint16_t w = (uint16_t)((i % 291u == 0u) ? SYNC_MARK : (0x5000u + i));

            if (am_chipset_disk_input(&g_a.chipset, w) != AM_OK
                    || am_chipset_disk_input(&g_b.chipset, w) != AM_OK) {
                stepped = 0;
            }
        }
        if (!elapse(&g_a, 1u) || !elapse(&g_b, 1u)) {
            stepped = 0;
            break;
        }
    }
    CHECK(stepped, "a whole PAL frame runs on both, with the same feed at the same CCK");
    CHECK(g_a.chipset.dsk_pt != READ_BUF && g_a.chipset.dsk_lencnt != 16u,
          "and the disk channel really did work during it - the run is not vacuous");
    CHECK(machine_state_equal(&g_a, &g_b),
          "*** and the two machines are STATE-IDENTICAL afterwards - the memcmp covers "
          "all EIGHTEEN disk fields for nothing (R0416's nine, less the retired "
          "dsk_datpend, plus R0464's FIFO and serializer clock), which is why ADR-0031 "
          "D1 kept every one of them a scalar and refused a storage back-pointer");
}

int main(void)
{
    printf("=== R0416 Disk DMA - the controller on the three fixed slots, the double-"
           "write interlock, the drive boundary and the model's first memory-writing "
           "DMA channel ===\n\n");

    test_group1_registers();
    printf("\n");
    test_group2_the_interlock();
    printf("\n");
    test_group3_read_dma();
    printf("\n");
    test_group4_wordsync();
    printf("\n");
    test_group5_dskbytr();
    printf("\n");
    test_group6_write_dma();
    printf("\n");
    test_group7_the_recorded_bugs();
    printf("\n");
    test_group8_interrupts();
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
