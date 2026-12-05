/*
 * R0557 - Spooky Town's two artefacts: the field's first sprite control
 * fetch is on line 25 (PAL) and line 20 (NTSC), CC-21 re-decided
 * (ADR-0028 Amendment A1, RATIFIED by Francesco 2026-11-10: "R0557: S1a a,
 * S1b a, S1c a, S2 a, S3" then "S3 b"; specs/test_sprite_control_line.md).
 *
 * ONE SOURCE BUILT TWICE, as R0556's test is: against aminds_machine
 * (test_sprite_ctrl_line) and, with R0557_TREE_REFERENCE, against
 * aminds_reference (test_sprite_ctrl_line_ref). The rule must hold in both.
 *
 * THE SCENARIO IS THE DEMO'S, REDUCED (no ADF byte; made-up words with the
 * demo's structure): the sprite pointers of channels 5 and 7 are stale at
 * the field's start; a Copper list loads SPR4PT..SPR7PT at line 24 (channel
 * 7's write completes after its slot A, $31); the header the lists carry is
 * POS $2C48 / $2C58, CTL $2C03 (VSTART 44, VSTOP 300); from line 44 the
 * Copper rewrites SPR7POS each line. A first field (the priming field) leaves
 * channels in non-FETCH_CONTROL states at the wrap; the second is observed.
 *
 *   T1  nothing fetched on lines 1-24, every channel FETCH_CONTROL at 24
 *   T2  line 25: the headers, pointers, WAIT_VSTART
 *   T3  line 44: channel 7 displays (its first fetch is H7 + 4)
 *   T4  line 44: channel 5's first fetched word is H5 + 4
 *   T5  lines 1-24 take no sprite slot: (a) the blitter's odd slots are open,
 *       (b) the 68000 is granted, (c) dma_slot_taken never set
 *   T6  line 25 takes them
 *   T7  line 0: no fetch (CC-21 clause 2, kept)
 *   T8  C-16: a channel ACTIVE at the wrap fetches no data on lines 0-24 and
 *       reads its pair on line 25
 *   T9  interlace: the same in a short and a long field
 *   T10 DMACON (S2 a, C-17): SPREN off across the 0 -> 1 boundary and line 25
 *   T11 NTSC (S3 b): the same rule at line 20
 *   T12 VSTART in 2-24 and the corner VSTART = 25
 *   T13 the armed flag at the wrap, and the collision bits it can set
 *
 * Every assertion a mutant must fail is printed "*** T<n>" so that
 * mutate_sprite_ctrl_line.sh can match it. The harness is this test's own
 * copy of tests/machine/test_sprite_dma.c's helpers (that file defines
 * main(), and it does not build against the Reference's headers; spec,
 * "Harness").
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, message) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

/* ---- THE TREE SHIM: Denise's sprite image and the CLXDAT read ---- */
#ifdef R0557_TREE_REFERENCE
#define TREE_NAME "the FROZEN REFERENCE tree"
/* In the Reference spr_armed, spr_data and spr_datb live in the chipset
 * (reference/include/aminds/am_chipset.h:1765-1767); Denise is deferred
 * and replayed through am_chipset_denise_sync. */
static void den_sync(am_machine_t *m) { (void)am_chipset_denise_sync(&m->chipset); }
static uint8_t  d_armed(am_machine_t *m, unsigned n) { den_sync(m); return m->chipset.spr_armed[n]; }
static uint16_t d_data(am_machine_t *m, unsigned n)  { den_sync(m); return m->chipset.spr_data[n]; }
static uint16_t d_datb(am_machine_t *m, unsigned n)  { den_sync(m); return m->chipset.spr_datb[n]; }
#else
#define TREE_NAME "the machine tree"
/* R0518 (ADR-0066 R-DN2): Denise's image is replayed from the line record,
 * so a read of it from outside the model goes through the test-only
 * continuation first. */
static const am_denise_t *den(am_machine_t *m)
{
    (void)am_machine_denise_continue(m);
    return &m->denise;
}
static uint8_t  d_armed(am_machine_t *m, unsigned n) { return den(m)->spr_armed[n]; }
static uint16_t d_data(am_machine_t *m, unsigned n)  { return den(m)->spr_data[n]; }
static uint16_t d_datb(am_machine_t *m, unsigned n)  { return den(m)->spr_datb[n]; }
#endif

static am_status_t bus_read16_status(am_machine_t *m, uint32_t address, uint16_t *value)
{
    return am_memory_read16(&m->memory, address, value);
}

/* CLXDAT through the bus. In the machine tree the collision bits enter CLXDAT
 * at the read (R0555, ADR-0085 D2); in the Reference Denise is synchronised
 * first (test_denise_collisions.c's discipline). The read clears it. */
static uint16_t clx_read(am_machine_t *m)
{
    uint16_t value = 0xEEEEu;

#ifdef R0557_TREE_REFERENCE
    (void)am_chipset_denise_sync(&m->chipset);
#endif
    if (bus_read16_status(m, 0x00DFF00Eu, &value) != AM_OK) {
        return 0xEEEEu;
    }
    return value;
}

/* ---- the harness (own copy; origin: tests/machine/test_sprite_dma.c) ---- */
#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_BLTEN  0x0040u
#define DMACON_COPEN  0x0080u
#define DMACON_SPREN  0x0020u
#define DMACON_ALL    0x7FFFu

/* ADR-0030, Figure 6-9 as read: sprite n's slot A and B */
#define SLOT_A(n)     ((uint16_t)(0x0015u + 4u * (unsigned)(n)))
#define SLOT_B(n)     ((uint16_t)(0x0017u + 4u * (unsigned)(n)))

#define OFF_SPRPTH(n) ((uint16_t)(0x0120u + (uint16_t)(n) * 4u))
#define OFF_SPRPTL(n) ((uint16_t)(0x0122u + (uint16_t)(n) * 4u))
#define OFF_SPRPOS(n) ((uint16_t)(0x0140u + (uint16_t)(n) * 8u))
#define OFF_COLOR00   0x0180u

#define COPPER_LIST   0x00002800u
#define NULL_LIST     0x00002C00u   /* $0000 $0000: a null header */
#define S5            0x00003000u   /* the stale lists of the field's start */
#define S7            0x00003100u
#define H5            0x00004000u   /* the demo's headers, made up */
#define H7            0x00004100u
#define C3            0x00004200u   /* a sprite that is ACTIVE at the wrap */
#define C2            0x00004300u
#define C4            0x00004400u
#define NTSC_C3       0x00004500u
#define BLIT_D        0x00006000u
#define CPU_PROBE     0x00001000u

#define LINE_FIRST_PAL  25u
#define LINE_FIRST_NTSC 20u

static am_machine_t g_m;

static void wr(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

static void put(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static void set_pointer(am_machine_t *m, unsigned n, uint32_t address)
{
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTH + 2u * n), (uint16_t)((address >> 16) & 0x0007u));
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_SPR0PTL + 2u * n), (uint16_t)(address & 0xFFFEu));
}

static void dmacon(am_machine_t *m, uint16_t bits)
{
    wr(m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | bits));
}

static int compose_with(am_machine_t *m, const am_machine_profile_t *profile)
{
    am_status_t status;

    memset(m, 0, sizeof(*m));
    status = (profile == NULL) ? am_machine_init(m) : am_machine_init_with_profile(m, profile);
#ifndef R0557_TREE_REFERENCE
    /* TEST-AUTHORING FINDING (recorded in the notes): the machine tree refuses a whole NTSC machine
     * (am_machine.c:142, R0518, "PAL only": Denise's process is PAL's), returning
     * AM_ERROR_INVALID_ARGUMENT AFTER the timing, chipset, bus and memory are composed and wired.
     * tests/machine/test_agnus_skeleton.c uses such an NTSC composition at bus level and ignores the
     * status; so does this test, for the NTSC case only, and it asserts the standard it got. */
    if (profile != NULL && profile->video_standard == AM_TIMING_STANDARD_NTSC) {
        status = AM_OK;
    }
#endif
    if (status != AM_OK) {
        return 0;
    }
    wr(m, AM_CHIPSET_CUSTOM_DMACON, DMACON_ALL);   /* every DMA channel off */
    return 1;
}

static int compose(am_machine_t *m) { return compose_with(m, NULL); }

/* Machine time advances ONLY through the bus (ADR-0013 D1 / 3(d)). */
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

static void elapse1(am_machine_t *m) { (void)am_bus_elapse(&m->bus, 1u, &m->memory); }

/* a sprite list: POS, CTL, then `pairs` display pairs seeded from `seed` */
static void put_list(uint32_t at, uint16_t pos, uint16_t ctl, uint16_t seed, unsigned pairs)
{
    unsigned i;

    put(&g_m, at, pos);
    put(&g_m, at + 2u, ctl);
    for (i = 0u; i < pairs; i++) {
        put(&g_m, at + 4u + 4u * i, (uint16_t)(seed + 2u * i));
        put(&g_m, at + 6u + 4u * i, (uint16_t)(seed + 2u * i + 1u));
    }
}

static uint32_t g_cl;   /* the Copper list's write cursor */
static void cl(uint16_t w1, uint16_t w2) { put(&g_m, g_cl, w1); put(&g_m, g_cl + 2u, w2); g_cl += 4u; }
static void cl_wait(unsigned line) { cl((uint16_t)((line << 8) | 1u), 0xFFFEu); }
static void cl_move_pt(unsigned n, uint32_t a)
{
    cl(OFF_SPRPTH(n), (uint16_t)((a >> 16) & 7u));
    cl(OFF_SPRPTL(n), (uint16_t)(a & 0xFFFEu));
}

/* The demo's lists, made up (spec): the Copper list, the stale lists, the
 * headers H5/H7, the ACTIVE-at-wrap list C3 (VSTART 300, VSTOP 400). */
static void lay_out_demo(void)
{
    unsigned line;

    put_list(NULL_LIST, 0x0000u, 0x0000u, 0u, 0u);
    put_list(S5, 0xFFFFu, 0x0000u, 0u, 0u);        /* a display pair read as a header */
    put_list(S7, 0xFFE0u, 0x001Fu, 0u, 0u);        /* POS $FFE0, CTL $001F: SV8 set */
    put_list(H5, 0x2C48u, 0x2C03u, 0x1111u, 8u);   /* VSTART 44, VSTOP 300, SH0 */
    put_list(H7, 0x2C58u, 0x2C03u, 0x7777u, 8u);
    put_list(C3, 0x2C40u, 0x9006u, 0xA000u, 40u);  /* SV8 + EV8: VSTART 300, VSTOP 400 */

    g_cl = COPPER_LIST;
    cl_wait(24);
    for (line = 0u; line < 6u; line++) {
        cl(OFF_COLOR00, 0x0000u);                  /* filler: the Copper's time, so that */
    }                                              /* SPR7PT completes after slot $31 */
    cl_move_pt(4, NULL_LIST);
    cl_move_pt(5, H5);
    cl_move_pt(6, NULL_LIST);
    cl_move_pt(7, H7);
    for (line = 44u; line < 50u; line++) {         /* from line 44: SPR7POS, VSTART = the line */
        cl_wait(line);
        cl(OFF_SPRPOS(7), (uint16_t)(((line & 0xFFu) << 8) | 0x0058u));
    }
    cl(0xFFFFu, 0xFFFEu);
}

static void start_copper(am_machine_t *m)
{
    wr(m, AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    wr(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)COPPER_LIST);
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
}

/* at line 0 of every field: the stale pointers of the demo, and channel 3's
 * list (set by the CPU at line 0, so that the "ACTIVE at the wrap" channel
 * has a known pointer when the new field begins) */
static void field_start_pointers(am_machine_t *m)
{
    set_pointer(m, 5, S5);
    set_pointer(m, 7, S7);
    set_pointer(m, 3, C3);
}

/* ================================================================== *
 * The slot probes of T5 and T6: a plain machine (sprite DMA, no Copper,
 * no bitplanes), observed on line `line`.
 * ================================================================== */
typedef struct {
    unsigned taken_slots;     /* sprite slots of the line whose dma_slot_taken was set */
    unsigned blit_denials;    /* blitter odd slots at $15..$33 with no step, no bitplane claim */
    uint32_t cpu_cost;        /* colour clocks a 68000 chip read issued at $15 took */
} probe_t;

static int probe_taken(unsigned line, unsigned *taken)
{
    uint16_t h;

    *taken = 0u;
    if (!compose(&g_m)) return 0;
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    if (!drive_to(&g_m, (uint16_t)line, 0u)) return 0;
    for (h = 0u; h < 227u; h++) {
        uint16_t at;

        elapse1(&g_m);
        /* after the step the claim standing is the one of the position the beam is at now (the
         * measured behaviour: dma_slot_taken is set by the tick that decides that position) */
        at = g_m.timing.hpos;
        if (at >= SLOT_A(0) && at <= 0x0033u && ((at - SLOT_A(0)) & 1u) == 0u
                && g_m.chipset.dma_slot_taken != 0u) {
            (*taken)++;
        }
    }
    return 1;
}

static int probe_blit(unsigned line, unsigned *denials)
{
    unsigned i;

    *denials = 0u;
    if (!compose(&g_m)) return 0;
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN | DMACON_BLTEN));
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTH, 0x0000u);
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTDPTL, (uint16_t)BLIT_D);
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTAFWM, 0xFFFFu);
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTALWM, 0xFFFFu);
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTCON0, (uint16_t)(0x0100u | 0x00F0u));   /* USED, LF $F0 */
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTCON1, 0x0000u);
    if (!drive_to(&g_m, (uint16_t)line, 0x0010u)) return 0;
    wr(&g_m, AM_CHIPSET_CUSTOM_BLTSIZE, (uint16_t)((1u << 6) | 16u));     /* 16 words, one row */
    for (i = 0u; i < 60u && g_m.chipset.blt_busy != 0u; i++) {
        elapse1(&g_m);
        if (g_m.timing.hpos >= SLOT_A(0) && g_m.timing.hpos <= 0x0033u
                && ((g_m.timing.hpos - SLOT_A(0)) & 1u) == 0u
                && g_m.chipset.blt_step_kind == (uint8_t)AM_CHIPSET_BLT_STEP_NONE
                && g_m.chipset.bpl_claimed == 0u) {
            (*denials)++;
        }
    }
    return 1;
}

static int probe_cpu(unsigned line, uint32_t *cost)
{
    uint16_t v = 0u;
    uint64_t before;

    *cost = 0u;
    if (!compose(&g_m)) return 0;
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    if (!drive_to(&g_m, (uint16_t)line, SLOT_A(0))) return 0;
    before = g_m.timing.cck;
    if (bus_read16_status(&g_m, CPU_PROBE, &v) != AM_OK) return 0;
    *cost = (uint32_t)(g_m.timing.cck - before);
    return 1;
}

/* ================================================================== *
 * The scenario's observations, PAL
 * ================================================================== */
static unsigned g_t2_ok;

/* T2's reading at line 25 of the observed field. Returns 1 when every
 * header is as the demo's lists carry it. */
static int read_t2(void)
{
    if (!drive_to(&g_m, 25u, (uint16_t)(SLOT_B(7) + 1u))) return 0;
    g_t2_ok = (g_m.chipset.spr_pos[5] == 0x2C48u && g_m.chipset.spr_ctl[5] == 0x2C03u
               && g_m.chipset.spr_pos[7] == 0x2C58u && g_m.chipset.spr_ctl[7] == 0x2C03u
               && g_m.chipset.spr_pt[5] == H5 + 4u && g_m.chipset.spr_pt[7] == H7 + 4u
               && g_m.chipset.spr_state[5] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART
               && g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART);
    return 1;
}

static void group_scenario(void)
{
    unsigned n;
    int all_fc = 1;

    printf("== the demo's scenario, PAL, %s ==\n", TREE_NAME);
    CHECK(compose(&g_m), "a machine composes");
    lay_out_demo();
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN | DMACON_COPEN));
    start_copper(&g_m);

    /* the priming field, 0: channel 3 and the others end it in non-FETCH_CONTROL states */
    field_start_pointers(&g_m);
    /* T7 on field 0's line 0 (nothing but the ACTIVE-less channels: pointers set above) */
    CHECK(drive_to(&g_m, 0u, (uint16_t)(SLOT_B(7) + 1u))
              && g_m.chipset.spr_pt[5] == S5 && g_m.chipset.spr_pt[7] == S7 && g_m.chipset.spr_pt[3] == C3,
          "*** T7 line 0 of the priming field: no sprite word fetched on line 0 "
          "(CC-21 clause 2, kept)");
    CHECK(drive_to(&g_m, 311u, 100u)
              && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_ACTIVE,
          "the priming field leaves channel 3 ACTIVE at the wrap (its header VSTART 300, "
          "VSTOP 400: the C-16 case)");

    /* the observed field, 1: wait for line 0, then the stale pointers */
    CHECK(drive_to(&g_m, 0u, 0u), "the machine reaches the observed field's line 0");
    field_start_pointers(&g_m);
    CHECK(drive_to(&g_m, 0u, (uint16_t)(SLOT_B(7) + 1u))
              && g_m.chipset.spr_pt[5] == S5 && g_m.chipset.spr_pt[7] == S7 && g_m.chipset.spr_pt[3] == C3,
          "*** T7 line 0 of the observed field: no sprite word fetched, ACTIVE channel 3 included "
          "(CC-21 clause 2, kept)");

    /* T1 + the scenario's precondition: SPR7PT's write completes after slot $31 of line 24 */
    CHECK(drive_to(&g_m, 24u, (uint16_t)(SLOT_B(7) - 1u)) && g_m.chipset.spr_pt[7] != H7,
          "precondition: on line 24 SPR7PT is not yet loaded at slot A of channel 7 "
          "(the demo's shape: h 4-64, after slot $31)");
    CHECK(drive_to(&g_m, 24u, 0x0090u), "the machine reaches line 24, h $90");
    for (n = 0u; n < 8u; n++) {
        if (g_m.chipset.spr_state[n] != (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL) all_fc = 0;
    }
    CHECK(all_fc,
          "*** T1 on line 24 every channel is FETCH_CONTROL: the 0 -> 1 reset happened "
          "(channels 3, 5 and 7 left the priming field in other states) and no pair was "
          "fetched on lines 1-24, which would have sent a channel to WAIT_VSTART");
    CHECK(g_m.chipset.spr_pt[5] == H5 && g_m.chipset.spr_pt[7] == H7 && g_m.chipset.spr_pt[3] == C3,
          "*** T1 the pointers on line 24 are what the Copper and the CPU wrote, never advanced "
          "by sprite DMA (ADR-0028 A1 D-A1.2 (2): nothing happens on lines 0-24)");

    /* T8, on the same field: channel 3 was ACTIVE at the wrap */
    CHECK(g_m.chipset.spr_pt[3] == C3 && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
          "*** T8 the C-16 case: the channel ACTIVE at the wrap was reset at 0 -> 1 and fetched no "
          "data word on lines 0-24 (its pointer is where the CPU left it)");

    /* T2 */
    CHECK(read_t2(),
          "the machine reaches line 25 after slot B of channel 7");
    CHECK(g_t2_ok,
          "*** T2 on line 25 the channels read the headers the Copper's pointers name: POS $2C48 / "
          "$2C58, CTL $2C03, pointers H + 4, WAIT_VSTART (the manual's pointer-update interval ends "
          "at line 25; node0169)");
    CHECK(g_m.chipset.spr_pos[3] == 0x2C40u && g_m.chipset.spr_ctl[3] == 0x9006u
              && g_m.chipset.spr_pt[3] == C3 + 4u
              && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
          "*** T8 the channel that was ACTIVE at the wrap reads its control pair on line 25 and "
          "waits for its VSTART");

    /* T4: line 44, slot A of channel 5 */
    CHECK(drive_to(&g_m, 44u, (uint16_t)(SLOT_A(5) + 1u)),
          "the machine reaches line 44 after slot A of channel 5");
    CHECK(g_m.chipset.spr_state[5] == (uint8_t)AM_CHIPSET_SPR_ACTIVE
              && g_m.chipset.spr_pt[5] == H5 + 6u && d_data(&g_m, 5) == 0x1111u,
          "*** T4 on line 44 the first word channel 5 fetches is H5 + 4, the display pair - not the "
          "header (the demo's columns and credits are complete)");
    /* T3: line 44, channel 7 */
    CHECK(drive_to(&g_m, 44u, (uint16_t)(SLOT_B(7) + 1u)),
          "the machine reaches line 44 after slot B of channel 7");
    CHECK(g_m.chipset.spr_state[7] == (uint8_t)AM_CHIPSET_SPR_ACTIVE
              && g_m.chipset.spr_pt[7] == H7 + 8u && d_data(&g_m, 7) == 0x7777u
              && d_datb(&g_m, 7) == 0x7778u && d_armed(&g_m, 7) == 1u,
          "*** T3 on line 44, with the Copper's POS write (VSTART 44), channel 7 is ACTIVE and "
          "fetches the display pair at H7 + 4: sprite 7 displays (on the old tree it holds the stale "
          "CTL $001F, whose SV8 puts VSTART at 256 + 44, and never matches)");
}

/* T5, T6: the slot probes at line 1, 24, 25, 26 (and 100 as the open baseline) */
static void group_slots(void)
{
    unsigned t1, t24, t25, t100, b1, b24, b25, b100;
    uint32_t c1, c24, c25, c100;

    printf("== which lines take the sprite slots, PAL, %s ==\n", TREE_NAME);
    CHECK(probe_taken(1u, &t1) && probe_taken(24u, &t24) && probe_taken(25u, &t25) && probe_taken(100u, &t100),
          "the four dma_slot_taken scans run");
    printf("  taken sprite slots: line 1: %u, line 24: %u, line 25: %u, line 100: %u\n", t1, t24, t25, t100);
    CHECK(t1 == 0u && t24 == 0u,
          "*** T5c lines 1 and 24 take no sprite slot (dma_slot_taken stays 0 at all sixteen)");
    CHECK(t25 == 16u,
          "*** T6c line 25 takes all sixteen sprite slots: every channel fetches its pair");
    CHECK(t100 == 0u,
          "a later line (100) of the same machine takes none: every channel waits for its VSTART "
          "(the baseline the probes compare against)");

    CHECK(probe_blit(1u, &b1) && probe_blit(24u, &b24) && probe_blit(25u, &b25) && probe_blit(100u, &b100),
          "the four blitter probes run");
    printf("  blitter odd slots denied at $15..$33: line 1: %u, line 24: %u, line 25: %u, line 100: %u\n",
           b1, b24, b25, b100);
    CHECK(b1 == 0u && b24 == 0u,
          "*** T5a a blit running through line 1 (and 24) finds every sprite slot open: the odd-slot "
          "rule (ADR-0036 A2, C-BL22) is not delayed by a sprite that fetches nothing");
    CHECK(b25 == 16u,
          "*** T6a on line 25 the blitter finds every sprite slot taken (all sixteen are odd colour clocks, "
          "$15..$33: the control pairs): sixteen denials");
    CHECK(b100 == 0u, "line 100 (the baseline): none");

    CHECK(probe_cpu(1u, &c1) && probe_cpu(24u, &c24) && probe_cpu(25u, &c25) && probe_cpu(100u, &c100),
          "the four 68000 probes run");
    printf("  a 68000 chip read issued at $15 takes: line 1: %u cck, line 24: %u, line 25: %u, line 100: %u\n",
           (unsigned)c1, (unsigned)c24, (unsigned)c25, (unsigned)c100);
    CHECK(c1 == c100 && c24 == c100,
          "*** T5b a 68000 read at the first sprite slot of line 1 (and 24) is granted as on any "
          "open line (am_bus.c: a taken fixed slot denies it, an open one does not)");
    CHECK(c25 > c100,
          "*** T6b the same read on line 25 is denied the taken sprite slot and waits longer");
}

/* T9: interlace, a short then a long field (T2's reading in each) */
static void group_interlace(void)
{
    unsigned f;
    int ok = 1;

    printf("== interlace, %s ==\n", TREE_NAME);
    CHECK(compose(&g_m), "a machine composes");
    lay_out_demo();
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN | DMACON_COPEN));
    wr(&g_m, AM_CHIPSET_CUSTOM_BPLCON0, 0x0004u);   /* LACE: the chipset hands it to the clock */
    start_copper(&g_m);
    for (f = 0u; f < 3u; f++) {
        unsigned lof_seen = 0u;

        if (!drive_to(&g_m, 0u, 0u)) { ok = 0; break; }
        field_start_pointers(&g_m);
        if (!read_t2()) { ok = 0; break; }
        lof_seen = g_m.timing.lof;
        printf("  field %u: lof %u, T2 reading %s\n", f, lof_seen, g_t2_ok ? "as the demo's headers" : "WRONG");
        if (f >= 1u && !g_t2_ok) ok = 0;
    }
    CHECK(ok,
          "*** T9 in interlace (a short and a long field) the headers are read on line 25 alike, "
          "from the field after the priming one (D-A1.5: line 25 is the same beam line in both)");
}

/* T10: DMACON (S2 a) */
static void group_dmacon(void)
{
    int ok_gate = 1;

    printf("== the DMACON corner (S2 a, C-17), %s ==\n", TREE_NAME);
    CHECK(compose(&g_m), "a machine composes");
    lay_out_demo();
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    set_pointer(&g_m, 3, C3);
    CHECK(drive_to(&g_m, 311u, 100u) && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_ACTIVE,
          "channel 3 is ACTIVE at the wrap (the scenario starts a non-FETCH_CONTROL state)");
    CHECK(drive_to(&g_m, 311u, 200u), "the machine is at the end of the field");
    wr(&g_m, AM_CHIPSET_CUSTOM_DMACON, DMACON_SPREN);          /* SPREN off, across 0 -> 1 */
    CHECK(drive_to(&g_m, 0u, 0u), "the machine reaches line 0");
    set_pointer(&g_m, 3, C3);
    CHECK(drive_to(&g_m, 28u, 0x0080u), "the machine reaches line 28 with SPREN still off");
    if (g_m.chipset.spr_pt[3] != C3) ok_gate = 0;
    CHECK(ok_gate,
          "T10 nothing is fetched while the gate is shut (trivial, kept for both S2 letters)");
    CHECK(g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
          "*** T10 the 0 -> 1 reset is NOT behind the DMACON gate: the channel is FETCH_CONTROL on "
          "line 28 although SPREN was off at the boundary (D-A1.2 (1), the Copper-reload precedent)");
    dmacon(&g_m, DMACON_SPREN);                                /* SPREN on at line 28 */
    CHECK(drive_to(&g_m, 30u, (uint16_t)(SLOT_B(7) + 1u)),
          "the machine reaches line 30");
    CHECK(g_m.chipset.spr_pos[3] == 0x2C40u && g_m.chipset.spr_ctl[3] == 0x9006u
              && g_m.chipset.spr_pt[3] == C3 + 4u
              && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
          "*** T10 (S2 a, C-17: characterisation) SPREN on after line 25: the pair is fetched at the "
          "first sprite slot of a line >= 25 at which the gate is open");
}

/* T11: NTSC (S3 b) */
static void group_ntsc(void)
{
    int ok = 1;

    printf("== NTSC (S3 b: the same rule, line 20), %s ==\n", TREE_NAME);
    CHECK(compose_with(&g_m, &am_machine_profile_a500_ntsc), "an NTSC machine composes");
    CHECK(g_m.timing.standard == AM_TIMING_STANDARD_NTSC, "it is NTSC");
    put_list(NTSC_C3, 0xC840u, 0x2C02u, 0xB000u, 40u);        /* VSTART 200, VSTOP 300 > 262: EV8 */
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    set_pointer(&g_m, 3, NTSC_C3);
    if (!drive_to(&g_m, 261u, 100u) || g_m.chipset.spr_state[3] != (uint8_t)AM_CHIPSET_SPR_ACTIVE) ok = 0;
    CHECK(ok, "an NTSC channel is ACTIVE at the wrap (its header: VSTART 200, VSTOP 300; the field has 262 lines)");
    CHECK(drive_to(&g_m, 0u, 0u), "the NTSC machine reaches the observed field");
    set_pointer(&g_m, 3, NTSC_C3);
    CHECK(drive_to(&g_m, 19u, (uint16_t)(SLOT_B(7) + 1u)),
          "the NTSC machine reaches line 19");
    CHECK(g_m.chipset.spr_pt[3] == NTSC_C3 && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL,
          "*** T11 NTSC: nothing is fetched on lines 0-19 and the channel is FETCH_CONTROL "
          "(the pointer-update interval ends at line 20; node0169, S3 b)");
    CHECK(drive_to(&g_m, 20u, (uint16_t)(SLOT_B(7) + 1u)),
          "the NTSC machine reaches line 20");
    CHECK(g_m.chipset.spr_pos[3] == 0xC840u && g_m.chipset.spr_ctl[3] == 0x2C02u
              && g_m.chipset.spr_pt[3] == NTSC_C3 + 4u
              && g_m.chipset.spr_state[3] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART,
          "*** T11 NTSC: the control pair is read on line 20");
}

/* T12: VSTART in 2-24 and the corner 25 */
static void group_vstart(void)
{
    printf("== VSTART in 2-24 and the corner, %s ==\n", TREE_NAME);
    CHECK(compose(&g_m), "a machine composes");
    put_list(C2, 0x0A40u, 0x1400u, 0xC000u, 40u);   /* VSTART 10, VSTOP 20 */
    put_list(C4, 0x1940u, 0x2800u, 0xD000u, 40u);   /* VSTART 25, VSTOP 40 */
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    set_pointer(&g_m, 2, C2);
    set_pointer(&g_m, 4, C4);
    CHECK(drive_to(&g_m, 1u, 0x0080u), "the machine reaches line 1");   /* fresh machine: start at 0 */
    /* line 0 passed with the pointers set before the first tick */
    CHECK(drive_to(&g_m, 12u, 0x0080u), "the machine reaches line 12");
    CHECK(g_m.chipset.spr_state[2] != (uint8_t)AM_CHIPSET_SPR_ACTIVE && g_m.chipset.spr_pt[2] == C2,
          "*** T12 a header with VSTART 10 is read on line 25, so on line 12 the channel has fetched "
          "nothing and is not ACTIVE: on the old tree it matched at line 10 and took data slots "
          "(the disclosed edge: VSTART <= 25 cannot match in the field)");
    CHECK(drive_to(&g_m, 27u, 0x0080u), "the machine reaches line 27");
    CHECK(g_m.chipset.spr_state[2] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART && g_m.chipset.spr_pt[2] == C2 + 4u
              && g_m.chipset.spr_state[4] == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART
              && g_m.chipset.spr_pt[4] == C4 + 4u,
          "*** T12 on line 27 the VSTART 10 and the VSTART 25 channels both hold their header and wait: "
          "VSTART 25 is on the line the pair is read, and a match is evaluated at slot A of a "
          "later line only");
}

/* T13: the armed flag at the wrap, and CLXDAT */
static void group_armed(void)
{
    uint16_t clx24, clx_late;
    unsigned armed24, armed26;

    printf("== the armed flag at the wrap, %s ==\n", TREE_NAME);
    CHECK(compose(&g_m), "a machine composes");
    put_list(NULL_LIST, 0x0000u, 0x0000u, 0u, 0u);
    dmacon(&g_m, (uint16_t)(DMACON_DMAEN | DMACON_SPREN));
    set_pointer(&g_m, 0, NULL_LIST);
    set_pointer(&g_m, 2, NULL_LIST);
    /* sprites 0 and 2, armed (DATA written) at the same horizontal position:
     * the sprite-to-sprite collision of the pairs 0/1 and 2/3, CLXDAT bit 9 */
    wr(&g_m, AM_CHIPSET_CUSTOM_SPR0POS, 0x0060u);
    wr(&g_m, AM_CHIPSET_CUSTOM_SPR2POS, 0x0060u);
    wr(&g_m, AM_CHIPSET_CUSTOM_SPR0DATA, 0xFFFFu);
    wr(&g_m, AM_CHIPSET_CUSTOM_SPR2DATA, 0xFFFFu);
    wr(&g_m, AM_CHIPSET_CUSTOM_CLXCON, 0x0000u);
    /* R0580 FIXTURE (specs/right_edge.txt RE-10.2, RE-2.3 (d), RE-5.1; ADR-0037 A3, RATIFIED by Francesco 2026-12-04, "a: ratifico
     * (Recommended)"): this group relied on the RESET window (DIWSTRT = DIWSTOP = 0), open on p 0..255 under the interval rule, for the
     * pair's collision at lores 192 to be in window (C-CX1). Under A3 the reset window is closed (HSTART 0 never matches Denise's counter),
     * so the window is opened explicitly: HSTART $40 = 64, HSTOP $C1 = 449, VSTART 0, VSTOP 256 - lores 192..207 in window on every line
     * 0..255, each line's flip-flop set by its own HSTART match. The assertions are unchanged. */
    wr(&g_m, AM_CHIPSET_CUSTOM_DIWSTRT, 0x0040u);
    wr(&g_m, AM_CHIPSET_CUSTOM_DIWSTOP, 0x00C1u);
    CHECK(drive_to(&g_m, 4u, 0x00C0u), "the machine reaches line 4");
    (void)clx_read(&g_m);                                    /* clears what lines 0-3 set (Denise lags the read by two lines at most) */
    CHECK(drive_to(&g_m, 24u, 0x00C0u), "the machine reaches line 24");
    armed24 = d_armed(&g_m, 0) && d_armed(&g_m, 2);
    CHECK(drive_to(&g_m, 27u, 0x00C0u), "the machine reaches line 27");
    armed26 = d_armed(&g_m, 0) || d_armed(&g_m, 2);
    clx24 = clx_read(&g_m);
    CHECK(drive_to(&g_m, 40u, 0x00C0u), "the machine reaches line 40");
    clx_late = clx_read(&g_m);
    printf("  armed on line 24: %u, armed on line 27: %u, CLXDAT read at line 27: $%04X, at line 40: $%04X\n",
           armed24, armed26, (unsigned)clx24, (unsigned)clx_late);
    CHECK(armed24 == 1u && armed26 == 0u,
          "*** T13 a sprite armed at the field's end stays armed on lines 2-24 and is disarmed by its "
          "CTL write on line 25 (the pair's second word; on the old tree line 1 disarms it)");
    CHECK((clx24 & 0x0200u) != 0u,
          "*** T13 Denise sets a sprite-to-sprite collision bit while the sprites stay armed "
          "(CLXDAT bit 9 read at line 27, covering lines 4-25: A1 D-A1.4's disclosed change)");
    CHECK((clx_late & 0x0200u) == 0u,
          "after the disarm no further collision is set (lines 27-40)");
}

int main(void)
{
    printf("=== R0557 T-CTRLLINE: the field's first sprite control fetch is on line 25 (PAL), 20 (NTSC); %s ===\n",
           TREE_NAME);
    group_scenario();
    group_slots();
    group_interlace();
    group_dmacon();
    group_ntsc();
    group_vstart();
    group_armed();
    printf("=== %d checks, %d failures ===\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
