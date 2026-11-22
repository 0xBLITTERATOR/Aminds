/*
 * r0565_common.h - R0565 (the games: seven model corrections A-G). The shared harness of the release's host tests
 * (releases/R0565_Games_Corrections/specs/spec.md sections A-G).
 *
 * EVERY TEST IS ONE SOURCE BUILT TWICE, as R0530's and R0563's are: against aminds_machine (the new machine) and, with
 * R0565_TREE_REFERENCE, against aminds_reference (the corrected Frozen Reference). The rules are the same text in both trees
 * (spec J item 7), so nothing in a test depends on which tree is linked unless it says so.
 *
 * FAIL-FIRST (spec "Common to every section"): built with -DR0565_BASE against the unchanged trees (main at 09482676), a
 * test reads the new state through the accessors below, which return the unchanged machine's value (0: the fields do not
 * exist there). That build is for the one measured fail-first run (docs/gate3/evidence/tests_first_*.txt) and is never built
 * by CMake.
 *
 * Every assertion a mutant must fail is printed "*** T-<id>" so that mutate_games.sh can match it.
 *
 * The harness patterns (compose a machine, seed chip RAM through the untimed storage path, park the Copper, dismiss the
 * overlay at reset) are the repository's own, from tests/machine/test_disk_dma.c and R0563's test_ipl_write_latency.c. They
 * are restated here, not #included, because those files define main().
 *
 * Nothing here reads the ROM or an ADF. BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#ifndef R0565_COMMON_H
#define R0565_COMMON_H

#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0565_BASE) && defined(R0565_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (BASE, before R0565)"
#elif defined(R0565_BASE)
#define TREE_NAME "the machine tree (BASE, before R0565)"
#elif defined(R0565_TREE_REFERENCE)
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

static inline int r0565_finish(const char *name)
{
    printf("\n%s (%s): %d checks, %d failed\n", name, TREE_NAME, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

/* ---------------------------------------------------------------- the new state, read through accessors */
#ifdef R0565_BASE
#define CIA_SDR_LEFT(c)     ((unsigned)0u)
#define CIA_SDR_PENDING(c)  ((unsigned)0u)
#define CPU_CUR_OPCODE(c)   ((unsigned)0u)
#define CPU_TRACE_PENDING(c) ((unsigned)0u)
#define SET_CPU_CUR_OPCODE(c, v) ((void)(c), (void)(v))
#define R0565_HAVE_RULES 0
#else
#define CIA_SDR_LEFT(c)     ((unsigned)(c)->sdr_out_left)
#define CIA_SDR_PENDING(c)  ((unsigned)(c)->sdr_out_pending)
#define CPU_CUR_OPCODE(c)   ((unsigned)(c)->cur_opcode)
#define CPU_TRACE_PENDING(c) ((unsigned)(c)->trace_pending)
#define SET_CPU_CUR_OPCODE(c, v) ((c)->cur_opcode = (uint16_t)(v))
#define R0565_HAVE_RULES 1
#endif

/* ---------------------------------------------------------------- machine helpers (the repository's patterns) */
#define R0565_SSP      0x00004000u
#define R0565_X        0x00001000u
#define R0565_PARK     0x00007F00u   /* the Copper's WAIT-forever */

static inline void seed16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static inline void seed32(am_machine_t *m, uint32_t address, uint32_t value)
{
    (void)am_memory_storage_write32(&m->memory, address, value);
}

static inline uint16_t peek16(am_machine_t *m, uint32_t address)
{
    uint16_t v = 0xEEEEu;

    (void)am_memory_storage_read16(&m->memory, address, &v);
    return v;
}

static inline uint32_t peek32(am_machine_t *m, uint32_t address)
{
    uint32_t v = 0xEEEEEEEEu;

    (void)am_memory_storage_read32(&m->memory, address, &v);
    return v;
}

static inline void chip_write(am_machine_t *m, uint8_t sel, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, sel, value);
}

/* The R0411 idiom: the Copper parked on a WAIT that never wakes, so a Copper running through chip RAM is not the subject. */
static inline void park_copper(am_machine_t *m)
{
    seed16(m, R0565_PARK, 0xFFFFu);
    seed16(m, R0565_PARK + 2u, 0xFFFEu);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(R0565_PARK & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, (uint8_t)AM_CHIPSET_CUSTOM_COPJMP1);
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

/* A reset machine whose reset vector is (ssp, pc), the overlay dismissed (R0563's machine_reset_dismissing_overlay). */
static inline am_status_t reset_to(am_machine_t *m, uint32_t ssp, uint32_t pc)
{
    unsigned char v[8];
    am_status_t status;

    v[0] = (unsigned char)(ssp >> 24); v[1] = (unsigned char)(ssp >> 16); v[2] = (unsigned char)(ssp >> 8);
    v[3] = (unsigned char)ssp;
    v[4] = (unsigned char)(pc >> 24); v[5] = (unsigned char)(pc >> 16); v[6] = (unsigned char)(pc >> 8);
    v[7] = (unsigned char)pc;
    status = am_memory_load_rom(&m->memory, v, 8u);
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    return am_memory_set_overlay(&m->memory, 0);
}

static inline int elapse(am_machine_t *m, uint32_t cck)
{
    return am_bus_elapse(&m->bus, cck, &m->memory) == AM_OK;
}

#endif /* R0565_COMMON_H */
