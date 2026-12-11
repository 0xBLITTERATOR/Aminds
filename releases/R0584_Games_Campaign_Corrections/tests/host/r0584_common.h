/*
 * r0584_common.h - R0584 (the games campaign: three small model corrections A, B, C). The shared harness of the release's host tests
 * (releases/R0584_Games_Campaign_Corrections/specs/spec.md sections A-C).
 *
 * EVERY TEST IS ONE SOURCE BUILT TWICE (R0565's shape): against aminds_machine (the new machine) and, with R0584_TREE_REFERENCE, against
 * aminds_reference (the corrected Frozen Reference). The rules are the same text in both trees (spec F item 6), so nothing in a test depends
 * on which tree is linked unless it says so. Section C's test is built against the two PAD2 libraries instead (test_camp_c_pad2.c).
 *
 * FAIL-FIRST (spec "Common to every section"): built with -DR0584_BASE against the unchanged trees (main at aff42c6a), the SAME source runs
 * and the new behaviours fail; that build is for the one measured fail-first run (docs/gate3/evidence/tests_first_base.txt) and is never built
 * by CMake. R0584_BASE changes only the tree's name in the report.
 *
 * Every assertion a mutant must fail is printed "*** T-<id>" so that mutate_camp.py can match it.
 *
 * The drive harness (a composed PAL machine, CIA-B DDRB := $FF, PRB written through am_memory_write8, elapse() between writes) restates the
 * pattern of tests/machine/test_disk_drive.c and releases/R0462_Drive_And_Medium/tests/host/drive_host_harness.h; the memory-map harness
 * that of tests/machine/test_memory_map.c. They are restated here, not #included, because those files define main() or carry a second CHECK.
 *
 * Nothing here reads the ROM or an ADF. BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#ifndef R0584_COMMON_H
#define R0584_COMMON_H

#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_cia.h"
#include "aminds/am_drive.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0584_BASE) && defined(R0584_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (BASE, before R0584)"
#elif defined(R0584_BASE)
#define TREE_NAME "the machine tree (BASE, before R0584)"
#elif defined(R0584_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (corrected)"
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

static inline int r0584_finish(const char *name)
{
    printf("\n%s (%s): %d checks, %d failed\n", name, TREE_NAME, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

static inline am_machine_t *new_machine(void)
{
    am_machine_t *m = calloc(1u, sizeof(am_machine_t));

    if (m == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    if (am_machine_init(m) != AM_OK) {
        fprintf(stderr, "am_machine_init failed\n");
        exit(2);
    }
    return m;
}

static inline int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

static inline void wr8(am_machine_t *m, uint32_t address, uint8_t value)
{
    (void)am_memory_write8(&m->memory, address, value);
}

static inline uint8_t rd8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    (void)am_memory_read8(&m->memory, address, &value);
    return value;
}

static inline uint16_t rd16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    (void)am_memory_read16(&m->memory, address, &value);
    return value;
}

/* ---------------------------------------------------------------- the drive harness (section A) */
#define CIAB_PRB_ADDR   0x00BFD100u    /* CIA-B r = 1 (PRB), the even byte of the window: $BFD000 | (1 << 8) */
#define CIAB_DDRB_ADDR  0x00BFD300u    /* CIA-B r = 3 (DDRB) */

/* PRB bits (Table 8-5): 0 STEP*, 1 DIREC, 2 SIDE, 3 SEL0*, 4-6 SEL1*-SEL3*, 7 MTR*. Each write is its own event: 8 CCK elapse after it. */
static inline void prb(am_machine_t *m, uint8_t value)
{
    wr8(m, CIAB_PRB_ADDR, value);
    (void)elapse(m, 8u);
}

/* A fresh composed machine in the power-up posture the drive harness uses (df0_power's order, THE LATCH FIRST, THEN THE DIRECTION: a reset
 * CIA-B's PRB latch is $00, so making the port an output first would be a select, a step and a motor-on in one write): PRB := $FF, DDRB := $FF,
 * PRB := $FF; the drive's prev_pins is $8F and its motor 0. */
static inline am_machine_t *drive_machine_with(const am_machine_profile_t *profile)
{
    am_machine_t *m = calloc(1u, sizeof(am_machine_t));

    if (m == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(2);
    }
    if (am_machine_init_with_profile(m, profile) != AM_OK) {
        fprintf(stderr, "am_machine_init_with_profile failed\n");
        exit(2);
    }
    prb(m, 0xFFu);
    wr8(m, CIAB_DDRB_ADDR, 0xFFu);
    (void)elapse(m, 8u);
    prb(m, 0xFFu);
    return m;
}

static inline am_machine_t *drive_machine(void)
{
    return drive_machine_with(&am_machine_profile_a500_pal);
}

#endif /* R0584_COMMON_H */
