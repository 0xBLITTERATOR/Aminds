/*
 * R0496 - the nasty-off release rule at node012B's own unit (ADR-0036
 * Amendment A2, RATIFIED 2026-09-23).
 *
 * What this suite asserts, and nothing else:
 *
 *   1. from an EVEN request the 68000 is unsatisfied for three colour
 *      clocks ($40 refused, $41 waited, $42 refused) and takes the
 *      released ODD slot $43 - D7-A2.1/A2.2/A2.3;
 *   2. from an ODD request ($41 waited, $42 refused, $43 waited) the
 *      release lands on the even $44 - the count is over colour clocks,
 *      not over the 68000's eligible ones;
 *   3. a release lands only on an OPEN slot: with a sprite fetch owning
 *      $15 the count holds and the grant moves to $16;
 *   4. the count resets on a satisfied access - the next access waits
 *      its own three;
 *   5. BLTPRI = 1 is untouched: refused for the blit's whole span;
 *   6. with no blit an odd request still waits for the grid - F-6 holds
 *      for the uncontended machine, `blt_released` never set;
 *   7. a PAUSED blit (BLTEN clear) holds nothing and releases nothing.
 *
 * The harness is test_blitter.c's, restated here rather than included:
 * a release's tests live in its own directory (2026-09-22).
 *
 * [R0549 / ADR-0036 Amendment A3 (decisions of Francesco 2026-11-01):
 * cases 1, 2, 4 and 5 are re-derived TWO COLOUR CLOCKS LATER. $41 is the
 * long blit's word-0 D slot, which finds nothing pending, moves no word
 * and no longer claims (D5-A3.1): a 68000 standing on $40 is granted it
 * at once (R0549's T-IDLE0/T-IDLE1). From $42 on every slot moves a word
 * (A1, D0, A2, D1, ...), so A2's count over refusals is exercised exactly
 * as before - the slots refused move, the rule does not. Cases 3, 6 and 7
 * are unchanged.]
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_timing.h"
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

#define DMACON_SET    0x8000u
#define DMACON_BLTPRI 0x0400u
#define DMACON_DMAEN  0x0200u
#define DMACON_BLTEN  0x0040u
#define DMACON_SPREN  0x0020u
#define USEA          0x0800u
#define USED          0x0100u

#define COPPER_PARK   0x00002800u
#define SPR_DATA      0x00003000u
#define BUF_A         0x00008000u
#define BUF_C         0x00008800u
#define BUF_D         0x00008C00u
#define LINE_CCK      227u

static am_machine_t g_m;

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

static void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static void park_the_copper(am_machine_t *m)
{
    put(m, COPPER_PARK, 0xFFFFu);
    put(m, COPPER_PARK + 2u, 0xFFFEu);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(COPPER_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

static void set_ptr(am_machine_t *m, uint8_t sel_h, uint8_t sel_l, uint32_t address)
{
    chip_write(m, sel_h, (uint16_t)((address >> 16) & 0x0007u));
    chip_write(m, sel_l, (uint16_t)(address & 0xFFFEu));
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

/*
 * A long A+D blit (64 words x 8 rows = 1,024 slots plus the flush) so
 * every access below lands inside it. `extra_dmacon` adds BLTPRI or
 * SPREN to the DMAEN|BLTEN posture. Returns standing on `start_hpos` +
 * 1 (the blit's first step) after a BLTSIZE write at `start_hpos`.
 */
static int start_blit(am_machine_t *m, uint16_t extra_dmacon, uint16_t start_hpos)
{
    CHECK(compose(m) == AM_OK, "a machine composes");
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | extra_dmacon));
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    /* line 1 or later (case 3 waits for line 25 itself, R0557) */
    while (m->timing.vpos == 0u) {
        (void)elapse(m, 1u);
    }
    if (!drive_to_hpos(m, start_hpos)) {
        CHECK(0, "the machine reached the start clock");
        return 0;
    }
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((8u << 6) | 0u)); /* h=8, w=64 */
    (void)elapse(m, 1u);
    return 1;
}

/* One ARBITRATED CPU read, traced; returns the colour clocks spent. */
static uint64_t timed_read(am_machine_t *m, am_bus_trace_record_t *rec, am_bus_trace_t *tr)
{
    uint16_t probe = 0u;
    uint64_t before = m->timing.cck;

    CHECK(am_bus_trace_attach(&m->bus, tr, rec, 16u) == AM_OK, "a trace attaches");
    CHECK(am_memory_read16(&m->memory, BUF_C, &probe) == AM_OK, "the CPU access completes");
    (void)am_bus_trace_detach(&m->bus);
    return m->timing.cck - before;
}

int main(void)
{
    static am_bus_trace_record_t rec[16];
    am_bus_trace_t tr;
    uint64_t spent;

    printf("test_blitter_nasty_unit (R0496, ADR-0036 A2)\n");

    /* ---- 1. even request: three colour clocks, the released slot is ODD */
    if (start_blit(&g_m, 0u, 0x003Fu)) {
        (void)elapse(&g_m, 2u);      /* R0549 / A3: stand on $42, word 1's A (was $40) */
        CHECK(g_m.timing.hpos == 0x0042u && g_m.chipset.blt_busy != 0u, "standing on $42 inside the blit");
        spent = timed_read(&g_m, rec, &tr);
        CHECK(spent == 3u && g_m.timing.hpos == 0x0045u,
              "*** 1. refused $42, waited $43, refused $44, GRANTED the released ODD $45: "
              "three colour clocks - node012B's \"three consecutive memory cycles\" at "
              "its own unit, \"approximately 280 ns\" (D7-A2.1, A2.3) [R0549 / A3: two "
              "clocks later than before]");
        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
              "...three thefts in the trace record - R0506: the blit holds $43 too "
              "(D0, a moving word), so the odd clock is a theft, not H-3's "
              "mis-phase; `waits` is retired to 0");
        CHECK(g_m.chipset.blt_released != 0u && g_m.chipset.blt_claimed == 0u
                  && g_m.chipset.blt_deny_count == 0u,
              "...`blt_released` is set in the granted clock, the blitter claimed "
              "nothing in it, the count is back to 0");
        (void)elapse(&g_m, 1u);
        CHECK(g_m.chipset.blt_released == 0u && g_m.chipset.blt_claimed != 0u,
              "...and one clock later the release is over: the blitter claims $46");
    }

    /* ---- 2. odd request: the count runs over colour clocks, the release lands EVEN */
    if (start_blit(&g_m, 0u, 0x003Fu)) {
        (void)elapse(&g_m, 3u);      /* R0549 / A3: stand on $43 (was $41) */
        CHECK(g_m.timing.hpos == 0x0043u, "standing on the ODD $43 inside the blit");
        spent = timed_read(&g_m, rec, &tr);
        CHECK(spent == 3u && g_m.timing.hpos == 0x0046u,
              "*** 2. waited $43, refused $44, waited $45, GRANTED the released $46 - "
              "three colour clocks again; the waited odd slots count (D7-A2.1) [R0549 / "
              "A3: two clocks later]");
        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
              "...three thefts (R0506: $43 and $45 are the blit's moving words, not mis-phases)");
    }

    /* ---- 3. the released slot must be OPEN: a sprite owns $15 */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        park_the_copper(&g_m);
        put(&g_m, SPR_DATA, 0x2A00u);
        put(&g_m, SPR_DATA + 2u, 0x2B00u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0PTH, 0x0000u);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_SPR0PTL, (uint16_t)(SPR_DATA & 0xFFFEu));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON,
                   (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | DMACON_SPREN));
        set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
        set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
        chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
        /* [R0557 / ADR-0028 Amendment A1 (RATIFIED by Francesco 2026-11-10): a sprite channel's first control fetch is on
         * line 25 (PAL), not line 1, so the sprite that owns $15 is there from line 25. Was: "while (vpos == 0u)" - line 1.] */
        while (g_m.timing.vpos < 25u) {
            (void)elapse(&g_m, 1u);
        }
        if (drive_to_hpos(&g_m, 0x000Fu)) {
            chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((8u << 6) | 0u));
            (void)elapse(&g_m, 3u);      /* stand on $12 */
            CHECK(g_m.timing.hpos == 0x0012u && g_m.chipset.blt_busy != 0u, "standing on $12 inside the blit");
            spent = timed_read(&g_m, rec, &tr);
            CHECK(spent == 4u && g_m.timing.hpos == 0x0016u,
                  "*** 3. refused $12, waited $13, refused $14 - the count is 3 at $15, "
                  "but $15 is the sprite's (a transfer happens in it, `dma_slot_taken`): "
                  "NOT open, the count HOLDS, and the release lands on $16 - four colour "
                  "clocks, one more than the open case (D7-A2.2: \"the next OPEN slot\")");
            CHECK(tr.count == 1u && rec[0].steal_wait == 4u && rec[0].waits == 0u,
                  "...four thefts ($12, $14 the blit's; $13 the blit's idle slot; $15 the "
                  "sprite's) - R0506: every denial is a held slot");
            CHECK(g_m.chipset.spr_pos[0] == 0x2A00u,
                  "...and the sprite's own fetch at $15 happened - the sprite outranks "
                  "both the blitter and the 68000 (node012B)");
        } else {
            CHECK(0, "the machine reached $0F");
        }
    }

    /* ---- 4. the count resets on a satisfied access */
    if (start_blit(&g_m, 0u, 0x003Fu)) {
        (void)elapse(&g_m, 2u);      /* R0549 / A3: from $42 (was $40) */
        spent = timed_read(&g_m, rec, &tr);
        CHECK(spent == 3u && g_m.timing.hpos == 0x0045u, "the first access takes its three, granted at $45");
        /*
         * The first cycle's two colour clocks are debt, settled at the head
         * of the next cycle (ADR-0015 D6): the second request is made at
         * $47, odd - waited $47, refused $48, waited $49, granted $4A. Five
         * clocks in all: two of debt and its OWN three. [R0549 / A3: every
         * clock two later than before.]
         */
        spent = timed_read(&g_m, rec, &tr);
        CHECK(spent == 5u && g_m.timing.hpos == 0x004Au,
              "*** 4. the second access pays its two clocks of debt and then waits its "
              "OWN three ($47, $48, $49), granted $4A - the count reset at the first "
              "grant; a stale count would have released the very next open slot");
        CHECK(tr.count == 1u && rec[0].steal_wait == 3u && rec[0].waits == 0u,
              "...three thefts in the second record (R0506)");
    }

    /* ---- 5. BLTPRI = 1 untouched */
    if (start_blit(&g_m, DMACON_BLTPRI, 0x003Fu)) {
        uint64_t before;
        uint16_t probe = 0u;

        (void)elapse(&g_m, 2u);      /* R0549 / A3: from $42, past word 0's open D slot */
        before = g_m.timing.cck;

        CHECK(am_memory_read16(&g_m.memory, BUF_C, &probe) == AM_OK, "the access completes");
        spent = g_m.timing.cck - before;
        CHECK(spent > 3u && g_m.chipset.blt_busy == 0u && g_m.chipset.blt_released == 0u,
              "*** 5. BLTPRI = 1: no release at all - the 68000 waits for the blit's "
              "whole span of moving words and `blt_released` is never set (node002F, "
              "unchanged by A2; R0549 / A3: the span from $42, every slot a moving word)");
    }

    /* ---- 6. no blit: an odd request still waits for the grid */
    {
        CHECK(compose(&g_m) == AM_OK, "a machine composes");
        park_the_copper(&g_m);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN));
        if (drive_to_hpos(&g_m, 0x0041u)) {
            spent = timed_read(&g_m, rec, &tr);
            CHECK(spent == 0u && g_m.timing.hpos == 0x0041u && g_m.chipset.blt_released == 0u,
                  "*** 6. no blit, request at the odd $41: granted at once on $41 - R0506: "
                  "the first open slot of either parity; nothing released, nothing waited");
            CHECK(tr.count == 1u && rec[0].steal_wait == 0u && rec[0].waits == 0u,
                  "...no theft, no wait");
        } else {
            CHECK(0, "the machine reached $41");
        }
    }

    /* ---- 7. a paused blit holds nothing and releases nothing */
    if (start_blit(&g_m, 0u, 0x003Fu)) {
        chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_BLTEN);   /* CLR BLTEN: pause */
        CHECK(g_m.chipset.blt_busy != 0u, "the blit is paused, BBUSY held (C-BL12)");
        /* $40's claim was made by $40's own tick before the pause write
         * (a chip_write costs no machine time); stand on $42, the first
         * even clock the paused blitter never claims. */
        (void)elapse(&g_m, 2u);
        CHECK(g_m.timing.hpos == 0x0042u && g_m.chipset.blt_claimed == 0u,
              "standing on $42, unclaimed: the paused blitter steps nothing");
        spent = timed_read(&g_m, rec, &tr);
        CHECK(spent == 0u && g_m.chipset.blt_released == 0u && g_m.chipset.blt_deny_count == 0u,
              "*** 7. the access is granted at once on its even slot: a paused blitter "
              "claims nothing, so the 68000 is not unsatisfied and nothing is released");
    }

    if (g_failures != 0) {
        printf("%d BLITTER NASTY UNIT CHECK(S) FAILED\n", g_failures);
        return 1;
    }
    printf("ALL BLITTER NASTY UNIT CHECKS PASSED\n");
    return 0;
}
