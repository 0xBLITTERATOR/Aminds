/*
 * r0585_common.h - R0585 (the Copper halts on a taken SKIP's skipped MOVE it may not write; ADR-0027 Amendment A2, CC-50). The shared harness of the
 * release's host test (releases/R0585_Copper_Skip_Halt/specs/spec.md section 4).
 *
 * THE TEST IS ONE SOURCE BUILT TWICE (R0565's and R0584's shape): against aminds_machine and, with R0585_TREE_REFERENCE, against aminds_reference (the
 * Frozen Reference corrected for the eleventh time). The rule is the same text in both trees (spec section 3), so nothing in a test depends on which tree
 * is linked unless it says so.
 *
 * FAIL-FIRST: the SAME source is linked, by hand and never by CMake, against the libraries of a `git archive` of the base commit (the merge that brought
 * R0584's tip in, before any R0585 code; tests/host/failfirst_base_r0585.sh), and the new behaviours fail there (docs/gate3/evidence/tests_first_base.txt).
 *
 * The helpers below RESTATE tests/machine/test_copper.c's (move_ir1, wait_ir1/2, skip_ir2, compose, list_put, arm, drive_to_hpos, run_to_mark, chip_write,
 * bus_read16): that file defines main() and cannot be included; the restatement is declared (spec section 4), as R0584's r0584_common.h declares its own.
 * Every expectation is written from ADR-0027 A2 and the AHRM encodings (F-CP2/F-CP4), never read back from the code under test.
 * Every assertion a mutant must fail is printed "*** T-S<n>" so that mutate_skip_halt.py can match it.
 *
 * Nothing here reads the ROM or an ADF. BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#ifndef R0585_COMMON_H
#define R0585_COMMON_H

#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0585_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree"
#else
#define TREE_NAME "the machine tree"
#endif

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { \
            printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); \
        } else { \
            printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); \
            g_failures++; \
        } \
    } while (0)

/* Literals, never imported from the implementation. */
#define OFF_BLTDDAT   0x0000u
#define OFF_BLTCON0   0x0040u   /* $40-$7E: CDANG's range */
#define OFF_BLTAFWM   0x0044u
#define OFF_BPL1MOD   0x0108u
#define OFF_BPL2MOD   0x010Au
#define DMACON_SET    0x8000u
#define DMACON_DMAEN  0x0200u
#define DMACON_COPEN  0x0080u
#define COPCON_CDANG  0x0002u
#define LIST1         0x00002000u
#define LIST2         0x00002400u
#define MARK1         0x4711
#define XVAL          0x5A5Au

static uint16_t move_ir1(uint16_t offset) { return (uint16_t)(offset & 0x01FEu); }
static uint16_t wait_ir1(uint16_t vp, uint16_t hp) { return (uint16_t)(((vp & 0xFFu) << 8) | (hp & 0xFEu) | 1u); }
static uint16_t wait_ir2(uint16_t ve, uint16_t he) { return (uint16_t)(0x8000u | ((ve & 0x7Fu) << 8) | (he & 0xFEu)); }
static uint16_t skip_ir2(uint16_t ve, uint16_t he) { return (uint16_t)(wait_ir2(ve, he) | 1u); }

static uint16_t bus_read16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    if (am_memory_read16(&m->memory, address, &value) != AM_OK) {
        return 0xEEEEu;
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

static void list_put(am_machine_t *m, uint32_t base, unsigned index, uint16_t ir1, uint16_t ir2)
{
    (void)am_memory_storage_write16(&m->memory, base + (uint32_t)index * 4u, ir1);
    (void)am_memory_storage_write16(&m->memory, base + (uint32_t)index * 4u + 2u, ir2);
}

static void arm(am_machine_t *m, uint32_t base)
{
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((base >> 16) & 0x0007u));
    chip_write(m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(base & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
}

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

static int drive_to_hpos(am_machine_t *m, uint16_t hpos)
{
    uint32_t guard = 2u * (uint32_t)AM_TIMING_CCK_PER_FRAME_PAL;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (guard-- > 0u) {
        if (m->timing.hpos == hpos) {
            return 1;
        }
        if (!elapse1(m)) {
            return 0;
        }
    }
    return 0;
}

static int run_to_halt(am_machine_t *m, uint32_t guard)
{
    while (guard-- > 0u) {
        if (!elapse1(m)) {
            return 0;
        }
        if (m->chipset.cop_state == (uint8_t)AM_CHIPSET_COP_HALTED) {
            return 1;
        }
    }
    return 0;
}

static int run_to_mark(am_machine_t *m, uint32_t guard)
{
    while (guard-- > 0u) {
        if (!elapse1(m)) {
            return 0;
        }
        if (m->chipset.bpl1mod == (int16_t)MARK1) {
            return 1;
        }
    }
    return 0;
}

static am_machine_t g_m;
static am_machine_t g_a;

/* ------------------------------------------------------------------ *
 * The list of T-S1 and T-S2, literally (spec section 4):
 *   +0 WAIT(0,0)   +4 SKIP (taken or not)   +8 the instruction after the SKIP
 *   +12 MOVE BPL1MOD <- MARK   +16 WAIT $FFFF,$FFFE (the end)
 * ------------------------------------------------------------------ */
typedef struct { uint16_t ir1; uint16_t ir2; } insn_t;

typedef struct {
    int      armed;              /* the list was assembled and the beam reached hpos $20 */
    int      halted;             /* cop_state == HALTED observed */
    int      marked;             /* BPL1MOD == MARK observed */
    uint8_t  state;
    uint32_t pc;
    uint16_t ir1, ir2;
    unsigned claims_total;       /* Copper claims from the arm to the end */
    int      compare_seen;       /* the SKIP's compare tick (SKIP_CMP left) observed */
    int      halted_at_compare;  /* HALTED already on the compare tick (the scratch form) */
    unsigned claims_after_cmp;   /* claims on the colour clocks AFTER the compare tick, to the end (the halt's own claim included) */
    unsigned cck_after_cmp;      /* colour clocks from the compare tick to the end */
} outcome_t;

/* after_cmp: -1 nothing; 0 or 1: COPCON := CDANG*bit written directly (no machine time) right after the compare tick, before the MOVE's slots (T-S11) */
static void run_list(am_machine_t *m, int cdang_before, int taken, insn_t skipped, int after_cmp, outcome_t *o)
{
    unsigned i;
    uint8_t prev;

    memset(o, 0, sizeof(*o));
    if (compose(m) != AM_OK) {
        return;
    }
    if (cdang_before) {
        chip_write(m, AM_CHIPSET_CUSTOM_COPCON, COPCON_CDANG);
    }
    list_put(m, LIST1, 0u, wait_ir1(0x00u, 0x00u), wait_ir2(0x7Fu, 0xFEu));
    if (taken) {
        list_put(m, LIST1, 1u, wait_ir1(0x00u, 0x00u), skip_ir2(0x7Fu, 0xFEu));   /* always satisfied: the beam is past (0,0) */
    } else {
        list_put(m, LIST1, 1u, wait_ir1(0xFFu, 0xFEu), skip_ir2(0x7Fu, 0xFEu));   /* never satisfied in line 0: V = $FF */
    }
    list_put(m, LIST1, 2u, skipped.ir1, skipped.ir2);
    list_put(m, LIST1, 3u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(m, LIST1, 4u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    if (!drive_to_hpos(m, 0x0020u)) {
        return;
    }
    arm(m, LIST1);
    o->armed = 1;
    prev = m->chipset.cop_state;
    for (i = 0u; i < 300u; i++) {
        uint8_t st;
        int cl;

        if (!elapse1(m)) {
            break;
        }
        st = m->chipset.cop_state;
        cl = am_chipset_copper_claims(&m->chipset) ? 1 : 0;
        o->claims_total += (unsigned)cl;
        if (o->compare_seen) {
            o->claims_after_cmp += (unsigned)cl;
            o->cck_after_cmp++;
        }
        if (!o->compare_seen && prev == (uint8_t)AM_CHIPSET_COP_SKIP_CMP && st != (uint8_t)AM_CHIPSET_COP_SKIP_CMP) {
            o->compare_seen = 1;
            if (st == (uint8_t)AM_CHIPSET_COP_HALTED) {
                o->halted_at_compare = 1;
            }
            if (after_cmp >= 0) {
                chip_write(m, AM_CHIPSET_CUSTOM_COPCON, (uint16_t)(after_cmp ? COPCON_CDANG : 0u));
            }
        }
        prev = st;
        if (st == (uint8_t)AM_CHIPSET_COP_HALTED) {
            o->halted = 1;
            break;
        }
        if (m->chipset.bpl1mod == (int16_t)MARK1) {
            o->marked = 1;
            break;
        }
    }
    o->state = m->chipset.cop_state;
    o->pc = m->chipset.cop_pc;
    o->ir1 = m->chipset.cop_ir1;
    o->ir2 = m->chipset.cop_ir2;
}

static inline int r0585_finish(const char *name)
{
    printf("\n%s (%s): %d checks, %d failed\n", name, TREE_NAME, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

#endif
