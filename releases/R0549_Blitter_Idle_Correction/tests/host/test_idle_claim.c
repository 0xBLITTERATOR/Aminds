/*
 * R0549 - an idle blitter slot leaves the bus open (ADR-0036 Amendment A3,
 * decisions taken by Francesco 2026-11-01: "R0549: D1 a, D2 sì, D3 a, D4
 * sì, D5 sì, D6 sì"; specs/blitter_idle.md section 2).
 *
 * ONE SOURCE BUILT TWICE, as R0530's and R0531's run tests are: against
 * aminds_machine (test_idle_claim) and, with R0549_TREE_REFERENCE, against
 * aminds_reference (test_idle_claim_ref). The rule must hold in both trees.
 *
 *   T-IDLE1  BLTPRI = 1: refused at $40 (A0), granted $41 - word 0's D
 *            slot moves nothing (R2) - one colour clock, one theft;
 *   T-IDLE0  the same with BLTPRI = 0, nothing released (A2 untouched);
 *   T-DUR    a blit finishes in the same colour clock with or without the
 *            68000 taking its idle slot, at either BLTPRI (R5, D5-A3.3);
 *   T-DONLY  a D-only blit ([D][IDLE]): claimed == (a word moved);
 *   T-ABCD   A, B, C, D and the flush claim; word 0's D does not;
 *   T-LINE   LINE + SING: every pixel's fourth slot claims, suppressed or
 *            not (C-BL24); the two middle slots never claim;
 *   T-ORDER  inside T-LINE: a SING-suppressed fourth slot IS claimed - a
 *            form reading blt_seq_pos after blt_step would release it;
 *   T-REL    (Gate 2 C2, "B2 i") BLTPRI = 0: A2's release lands on IDLE
 *            entries and the blit lasts longer with the 68000 - the
 *            measured form pinned (C-BL25);
 *   T-CONT   (Gate 2 C11) BLTPRI = 1, the 68000 back to back through a
 *            D-only blit: served in the idle slots, no clock lost.
 *
 * The harness is R0496's (test_blitter_nasty_unit.c), restated here: a
 * release's tests live in its own directory (2026-09-22).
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
#define USEA          0x0800u
#define USEB          0x0400u
#define USEC          0x0200u
#define USED          0x0100u
#define LINEM         0x0001u
#define SING          0x0002u
#define SIGNL         0x0040u

#define COPPER_PARK   0x00002800u
#define BUF_A         0x00008000u
#define BUF_B         0x00008400u
#define BUF_C         0x00008800u
#define BUF_D         0x00008C00u
#define LINE_PLANE    0x00010000u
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

/* The machine composed, the Copper parked, blitter DMA only (plus BLTPRI
 * when asked), on line 1 or later. */
static void posture(am_machine_t *m, uint16_t extra_dmacon)
{
    CHECK(compose(m) == AM_OK, "a machine composes");
    park_the_copper(m);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, 0x7FFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_BLTEN | extra_dmacon));
    while (m->timing.vpos == 0u) {
        (void)elapse(m, 1u);
    }
}

/* test_blitter's group-6 blit: three words, A+D, so N = 2 per word plus
 * the flush - $40 A0, $41 D (word 0: nothing pending), $42 A1, $43 D0,
 * $44 A2, $45 D1, $46 flush D2 - started by a chipset write at the odd
 * clock $3F. Returns standing on $40, the blit's first step. */
static int start_three_word(am_machine_t *m, uint16_t extra_dmacon)
{
    posture(m, extra_dmacon);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USED | 0x00F0u));
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    if (!drive_to_hpos(m, 0x003Fu)) {
        CHECK(0, "the machine reached $3F");
        return 0;
    }
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 3u));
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

/* Colour clocks from the BLTSIZE write to the clock BBUSY falls in. */
static uint64_t run_to_end(am_machine_t *m, uint64_t start)
{
    unsigned guard = 0u;

    while (m->chipset.blt_busy != 0u && guard < 100000u) {
        (void)elapse(m, 1u);
        guard++;
    }
    return m->timing.cck - start;
}

/* Every executed step of a blit, one colour clock at a time: the number of
 * steps, of steps whose claim is not (kind != IDLE), of IDLE steps, and the
 * claim of each moving kind seen. */
struct census {
    unsigned steps, mismatched, idle, idle_claimed, moving_unclaimed;
    unsigned seen_a, seen_b, seen_c, seen_d;
    uint8_t last_kind, last_claimed;
};

static void step_census(am_machine_t *m, struct census *c)
{
    unsigned guard = 0u;

    memset(c, 0, sizeof(*c));
    while (m->chipset.blt_busy != 0u && guard < 100000u) {
        (void)elapse(m, 1u);
        guard++;
        if (m->chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
            continue;
        }
        c->steps++;
        c->last_kind = m->chipset.blt_step_kind;
        c->last_claimed = m->chipset.blt_claimed;
        switch (m->chipset.blt_step_kind) {
        case AM_CHIPSET_BLT_STEP_A: c->seen_a++; break;
        case AM_CHIPSET_BLT_STEP_B: c->seen_b++; break;
        case AM_CHIPSET_BLT_STEP_C: c->seen_c++; break;
        case AM_CHIPSET_BLT_STEP_D: c->seen_d++; break;
        default: break;
        }
        if (m->chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_IDLE) {
            c->idle++;
            if (m->chipset.blt_claimed != 0u) {
                c->idle_claimed++;
                c->mismatched++;
            }
        } else if (m->chipset.blt_claimed == 0u) {
            c->moving_unclaimed++;
            c->mismatched++;
        }
    }
}

static void t_idle(uint16_t bltpri)
{
    static am_bus_trace_record_t rec[16];
    am_bus_trace_t tr;
    uint64_t spent;

    if (!start_three_word(&g_m, bltpri)) {
        return;
    }
    CHECK(g_m.timing.hpos == 0x0040u && g_m.chipset.blt_busy != 0u
              && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_A
              && g_m.chipset.blt_claimed != 0u,
          "standing on $40: the blit's A0 moved a word and claimed the slot");
    spent = timed_read(&g_m, rec, &tr);
    if (bltpri != 0u) {
        CHECK(spent == 1u && g_m.timing.hpos == 0x0041u,
              "*** T-IDLE1 (BLTPRI = 1): refused at $40, GRANTED $41 - word 0's D slot, "
              "nothing pending, moves no word and claims nothing (A3 D5-A3.1, D1 (a): "
              "the blitter never yields a slot it USES; an idle one is not used)");
    } else {
        CHECK(spent == 1u && g_m.timing.hpos == 0x0041u,
              "*** T-IDLE0 (BLTPRI = 0): the same - granted $41, one colour clock; A2's "
              "count never reached 3");
    }
    CHECK(tr.count == 1u && rec[0].steal_wait == 1u && rec[0].waits == 0u,
          "...one theft ($40, the A0 transfer) and no wait");
    CHECK(g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_IDLE
              && g_m.chipset.blt_claimed == 0u && g_m.chipset.blt_released == 0u,
          "...in $41 the blitter EXECUTED its idle step (the blit advanced) and claimed "
          "nothing; nothing was RELEASED - an idle slot is not A2's released cycle");
    CHECK(g_m.chipset.blt_busy != 0u,
          "...and the blit is still running: the 68000 got its slot inside it");
}

static void t_dur(void)
{
    static am_bus_trace_record_t rec[16];
    am_bus_trace_t tr;
    uint64_t start, alone, with_cpu, with_cpu_pri, alone_pri;

    if (!start_three_word(&g_m, 0u)) {
        return;
    }
    start = g_m.timing.cck - 1u;
    alone = run_to_end(&g_m, start);

    if (!start_three_word(&g_m, 0u)) {
        return;
    }
    start = g_m.timing.cck - 1u;
    (void)timed_read(&g_m, rec, &tr);
    with_cpu = run_to_end(&g_m, start);

    if (!start_three_word(&g_m, DMACON_BLTPRI)) {
        return;
    }
    start = g_m.timing.cck - 1u;
    alone_pri = run_to_end(&g_m, start);

    if (!start_three_word(&g_m, DMACON_BLTPRI)) {
        return;
    }
    start = g_m.timing.cck - 1u;
    (void)timed_read(&g_m, rec, &tr);
    with_cpu_pri = run_to_end(&g_m, start);

    CHECK(alone == with_cpu && alone_pri == with_cpu_pri && alone == alone_pri && alone == 7u,
          "*** T-DUR: the blit's BBUSY falls in the same colour clock ($46, its flush's "
          "own clock, 7 after the BLTSIZE write at $3F) whether or not the 68000 takes $41, at "
          "BLTPRI 0 and 1 - the idle step still executes in its slot; only the claim "
          "is withdrawn (D5-A3.3, R5). Its single access never brings A2's count to 3, so at "
          "BLTPRI = 0 it does not reach C-BL25: T-REL does (Gate 2 N10)");
}

static void t_donly(void)
{
    struct census c;

    posture(&g_m, DMACON_BLTPRI);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00FFu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((2u << 6) | 4u));
    step_census(&g_m, &c);
    CHECK(c.steps == 16u && c.seen_d == 8u && c.idle == 8u,
          "a D-only blit, 4 words x 2 rows: the template is [D][IDLE] (N = 2), sixteen "
          "steps, eight writes and eight idle entries");
    CHECK(c.mismatched == 0u && c.idle_claimed == 0u && c.moving_unclaimed == 0u,
          "*** T-DONLY: on every step the claim is exactly 'a word moved' - every write "
          "claims, no idle entry claims (A3 D5-A3.1)");
}

static void t_abcd(void)
{
    struct census c;

    posture(&g_m, DMACON_BLTPRI);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, AM_CHIPSET_CUSTOM_BLTAPTL, BUF_A);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTBPTH, AM_CHIPSET_CUSTOM_BLTBPTL, BUF_B);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, BUF_C);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USEB | USEC | USED | 0x00CAu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((2u << 6) | 3u));
    step_census(&g_m, &c);
    CHECK(c.steps == 25u && c.seen_a == 6u && c.seen_b == 6u && c.seen_c == 6u
              && c.seen_d == 6u && c.idle == 1u,
          "an A+B+C+D blit, 3 words x 2 rows: [A][B][C][D] per word plus the flush - "
          "25 steps, six of each fetch, six writes (five in-word plus the flush) and ONE "
          "step that moved nothing: word 0's D, with no word pending");
    CHECK(c.moving_unclaimed == 0u,
          "*** T-ABCD: every A, B, C and D transfer claims its slot (D5-A3.1: every "
          "other entry is unchanged)");
    CHECK(c.idle_claimed == 0u,
          "...and word 0's D, which finds nothing pending, claims nothing (R2: the claim "
          "follows the transfer, as Table 6-2 draws it '-')");
    CHECK(c.last_kind == (uint8_t)AM_CHIPSET_BLT_STEP_D && c.last_claimed != 0u,
          "...the flush D, the blit's last step, claims (C-BL11 unchanged)");
}

static void t_line(void)
{
    unsigned guard = 0u, k = 0u;
    unsigned d_slots = 0u, d_unclaimed = 0u, d_suppressed = 0u, d_suppressed_claimed = 0u;
    unsigned mid_claimed = 0u, c_unclaimed = 0u;
    /* (0,0) to (15,2): dx = 15, dy = 2, octant code $11 (x major, both
     * positive - node02DF simpleline's first case); 4dy - 2dx = -22, so
     * SIGN; BLTAMOD = 4(dy - dx) = -52, BLTBMOD = 4dy = 8 (node0128/0129). */
    const uint16_t dx = 15u, dy = 2u;

    posture(&g_m, DMACON_BLTPRI);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, LINE_PLANE);
    set_ptr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, LINE_PLANE);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAPTH, 0x0000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAPTL, (uint16_t)(4u * dy - 2u * dx));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAMOD, (uint16_t)(4u * dy - 4u * dx));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBMOD, (uint16_t)(4u * dy));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCMOD, 40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTDMOD, 40u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTADAT, 0x8000u);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTBDAT, 0xFFFFu);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEA | USEC | USED | 0x00CAu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, (uint16_t)(0x0010u | SIGNL | SING | LINEM));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)(((dx + 1u) << 6) | 2u));
    CHECK(g_m.chipset.blt_busy != 0u && (g_m.chipset.blt_con1 & LINEM) != 0u,
          "a LINE blit with SING over a shallow line (16 pixels, 3 rows) is running");
    while (g_m.chipset.blt_busy != 0u && guard < 10000u) {
        (void)elapse(&g_m, 1u);
        guard++;
        if (g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE) {
            continue;
        }
        switch (k % 4u) {
        case 0u:
            if (g_m.chipset.blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_C
                    || g_m.chipset.blt_claimed == 0u) {
                c_unclaimed++;
            }
            break;
        case 3u:
            d_slots++;
            if (g_m.chipset.blt_claimed == 0u) {
                d_unclaimed++;
            }
            if (g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_IDLE) {
                d_suppressed++;
                if (g_m.chipset.blt_claimed != 0u) {
                    d_suppressed_claimed++;
                }
            }
            break;
        default:
            if (g_m.chipset.blt_claimed != 0u) {
                mid_claimed++;
            }
            break;
        }
        k++;
    }
    CHECK(k == 64u && d_slots == 16u,
          "the line ran 16 pixels x 4 slots = 64 steps (C-BL3: [C][IDLE][IDLE][D] per "
          "pixel, node012A's 8 ticks a pixel)");
    CHECK(c_unclaimed == 0u, "...every pixel's first slot is a C fetch and claims");
    CHECK(mid_claimed == 0u,
          "*** T-LINE: the two middle IDLE slots of every pixel claim NOTHING (D5-A3.1)");
    CHECK(d_suppressed > 0u,
          "...SING suppressed at least one pixel's write (the case below is not vacuous)");
    CHECK(d_unclaimed == 0u && d_suppressed_claimed == d_suppressed,
          "*** T-LINE / T-ORDER: every pixel's fourth slot CLAIMS, written or suppressed "
          "by SING (C-BL24, D3 (a)) - which also proves the position is read BEFORE "
          "blt_step: read after it, position 3 is never seen and the suppressed slots "
          "would be released");
}

/* A blit run to BBUSY's fall, either alone or with the 68000 reading chip
 * RAM for its whole span: one access, then `gap` colour clocks without one
 * (a loop's non-bus time), again and again. Returns the blit's colour clocks
 * and the 68000's accesses. A colour clock the blit loses with the 68000
 * present is a RELEASE (A2): with A3, an open no-move slot the 68000 takes
 * costs the blit nothing (T-DUR), and a moving slot is never the 68000's
 * at BLTPRI = 0 except through a release. */
struct contended {
    uint64_t cck;
    unsigned reads, releases;
};

static void run_contended(am_machine_t *m, int with_cpu, uint32_t gap, struct contended *r)
{
    uint64_t start = m->timing.cck;
    unsigned guard = 0u;
    uint16_t probe = 0u;

    memset(r, 0, sizeof(*r));
    while (m->chipset.blt_busy != 0u && guard < 100000u) {
        guard++;
        if (!with_cpu) {
            (void)elapse(m, 1u);
            continue;
        }
        (void)am_memory_read16(&m->memory, BUF_C + 0x200u, &probe);
        r->reads++;
        if (gap != 0u) {
            (void)elapse(m, gap);
        }
    }
    r->cck = m->timing.cck - start;
}

/* B+C+D, 4 words x 8 rows: [B][C][D][IDLE] per word (USE 7, N = 4). */
static void start_bcd(am_machine_t *m, uint16_t extra_dmacon)
{
    posture(m, extra_dmacon);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTBPTH, AM_CHIPSET_CUSTOM_BLTBPTL, BUF_B);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTCPTH, AM_CHIPSET_CUSTOM_BLTCPTL, BUF_C);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTADAT, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USEB | USEC | USED | 0x00CAu));
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((8u << 6) | 4u));
}

/* C2 (Gate 2 B2, Francesco 2026-11-01 "B2 i"): THE MEASURED FORM IS PINNED
 * (convention C-BL25). At BLTPRI = 0, A2's release is decided before the
 * step, so it can land on an IDLE entry - with [B][C][D][IDLE], the three
 * refusals bring the count to 3 at the idle slot - and the blit loses that
 * colour clock: its duration depends on the 68000. The pinned numbers are
 * this tree's, measured 2026-11-01: alone 132 CCK; with the 68000 (one
 * access, then 4 CCK without) 152 CCK. Form (ii) - the idle step runs when a
 * release would land on it, counted as the 68000 satisfied - gives 137 CCK
 * on the same blit (mutant M6). */
static void t_rel(void)
{
    struct contended alone, cpu;

    start_bcd(&g_m, 0u);
    run_contended(&g_m, 0, 0u, &alone);
    start_bcd(&g_m, 0u);
    run_contended(&g_m, 1, 4u, &cpu);
    printf("  [INFO] B+C+D at BLTPRI = 0: alone %llu CCK; with the 68000 %llu CCK (%u accesses)\n",
           (unsigned long long)alone.cck, (unsigned long long)cpu.cck, cpu.reads);
    CHECK(alone.cck == 132u,
          "a B+C+D blit of 4 words x 8 rows takes 132 colour clocks alone (32 words x 4 slots, "
          "plus the flush and the start)");
    CHECK(cpu.cck == 152u,
          "*** T-REL: with the 68000 contending at BLTPRI = 0 it takes 152 - twenty colour clocks "
          "lost to A2's releases, decided before the step; form (ii), which runs the idle step "
          "instead of releasing on an IDLE entry, loses five (137), so fifteen of the twenty "
          "land on IDLE entries: form (i), the measured form, C-BL25 (Francesco \"B2 i\")");
    CHECK(cpu.cck > alone.cck,
          "*** T-REL: ...so at BLTPRI = 0 a blit's duration depends on the 68000, through A2's "
          "release (D5-A3.3 and R5 as restated: exact at BLTPRI = 1 only)");
}

/* C11 (Gate 2 N10): the continuous-CPU case at BLTPRI = 1. A D-only blit
 * ([D][IDLE]) with the 68000 reading back to back: it is served in the idle
 * slots and the blit is not delayed by a single colour clock. */
static void start_donly_pri(am_machine_t *m)
{
    posture(m, DMACON_BLTPRI);
    set_ptr(m, AM_CHIPSET_CUSTOM_BLTDPTH, AM_CHIPSET_CUSTOM_BLTDPTL, BUF_D);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(USED | 0x00FFu));
    chip_write(m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    chip_write(m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((8u << 6) | 4u));
}

static void t_cont(void)
{
    struct contended alone, cpu;

    start_donly_pri(&g_m);
    run_contended(&g_m, 0, 0u, &alone);
    start_donly_pri(&g_m);
    run_contended(&g_m, 1, 0u, &cpu);
    printf("  [INFO] D-only at BLTPRI = 1: alone %llu CCK; with the 68000 %llu CCK (%u accesses)\n",
           (unsigned long long)alone.cck, (unsigned long long)cpu.cck, cpu.reads);
    CHECK(cpu.cck == alone.cck,
          "*** T-CONT: at BLTPRI = 1 a D-only blit with the 68000 reading back to back ends in "
          "the same colour clock as alone (D5-A3.3: exact at BLTPRI = 1)");
    CHECK(cpu.reads >= 30u,
          "*** T-CONT: ...and the 68000 was served inside the blit, in its idle slots (32 IDLE "
          "entries in 4 words x 8 rows); under C-BL1 it would have had none until the end");
}

int main(void)
{
#ifdef R0549_TREE_REFERENCE
    printf("test_idle_claim (R0549, ADR-0036 A3) - the FROZEN REFERENCE tree\n");
#else
    printf("test_idle_claim (R0549, ADR-0036 A3) - the machine tree\n");
#endif
    t_idle(DMACON_BLTPRI);
    t_idle(0u);
    t_dur();
    t_donly();
    t_abcd();
    t_line();
    t_rel();
    t_cont();
    if (g_failures != 0) {
        printf("%d IDLE CLAIM CHECK(S) FAILED\n", g_failures);
        return 1;
    }
    printf("ALL IDLE CLAIM CHECKS PASSED\n");
    return 0;
}
