/*
 * r0586_common.h - R0586 (the 68000's held-word queue, ADR-0035 Amendment A1, CC-51; RATIFIED 2026-12-12). The shared harness of the release's host tests
 * (releases/R0586_CPU_Prefetch_Queue/specs/spec.md section 8).
 *
 * THE TESTS ARE ONE SOURCE BUILT TWICE (R0565's, R0584's and R0585's shape): against aminds_machine and, with R0586_TREE_REFERENCE, against
 * aminds_reference (the Frozen Reference corrected for the twelfth time). The rule is the same text in both trees (specs/reference_correction_plan.md).
 *
 * FAIL-FIRST: the SAME source is compiled with R0586_BASE and linked, by hand and never by CMake, against the libraries of a `git archive` of the base
 * commit (0a8c220d, the merge of origin/main before any R0586 code; tests/host/failfirst_base_r0586.sh). The base has no queue members, so under
 * R0586_BASE the state macros below read as "absent" (PQ_HAVE 0) and the state checks fail there by construction; the behaviour checks fail there
 * because the base executes the word in memory.
 *
 * The machine helpers RESTATE releases/R0565_Games_Corrections/tests/host/r0565_common.h's (seed16/32, peek16/32, chip_write, park_copper, new_machine,
 * reset_to): that header carries R0565's own base macros and names; the restatement is declared, as R0585's r0585_common.h declares its own.
 * Every expectation is written from specs/order_table.md (the HELD/NEW columns) and spec.md section 4, never read back from the code under test.
 * Every assertion a mutant must fail is printed "*** T-P<n>" so that mutate_prefetch_queue.py can match it.
 *
 * Nothing here reads the ROM or an ADF. BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#ifndef R0586_COMMON_H
#define R0586_COMMON_H

#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_cpu.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0586_BASE) && defined(R0586_TREE_REFERENCE)
#define TREE_NAME "the FROZEN REFERENCE tree (BASE, before R0586)"
#elif defined(R0586_BASE)
#define TREE_NAME "the machine tree (BASE, before R0586)"
#elif defined(R0586_TREE_REFERENCE)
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

static inline int r0586_finish(const char *name)
{
    printf("%s (%s): %d checks, %d failed\n", name, TREE_NAME, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}

/* The queue's state (spec section 3): (pq_pc, pq_w[2], pq_valid) and the per-step indicator pq_step. Absent on the base. */
#ifdef R0586_BASE
#define PQ_HAVE 0
#define PQ_VALID(c)   ((unsigned)0xFFu)
#define PQ_PC(c)      ((unsigned)0xFFFFFFFFu)
#define PQ_W(c, i)    ((unsigned)0xFFFFFu)
#define PQ_STEP(c)    ((unsigned)0xFFu)
#define PQ_SET(c, pc, w0, w1, v) ((void)(c), (void)(pc), (void)(w0), (void)(w1), (void)(v))
#define PQ_CLEAR(c)   ((void)(c))
#else
#define PQ_HAVE 1
#define PQ_VALID(c)   ((unsigned)(c)->pq_valid)
#define PQ_PC(c)      ((unsigned)(c)->pq_pc)
#define PQ_W(c, i)    ((unsigned)(c)->pq_w[(i)])
#define PQ_STEP(c)    ((unsigned)(c)->pq_step)
#define PQ_SET(c, pc, w0, w1, v) do { (c)->pq_pc = (uint32_t)(pc); (c)->pq_w[0] = (uint16_t)(w0); (c)->pq_w[1] = (uint16_t)(w1); \
                                      (c)->pq_valid = (uint8_t)(v); } while (0)
#define PQ_CLEAR(c)   ((c)->pq_valid = 0u)
#endif

/* Literals, never imported from the implementation (the PRM encodings). */
#define OP_NOP        0x4E71u
#define OP_MOVEQ_1_D1 0x7201u   /* the [A] canvas */
#define OP_MOVEQ_1_D2 0x7401u   /* the [B] canvas */
#define R0586_SSP     0x00004000u
#define R0586_X       0x00001000u
#define R0586_PARK    0x00007F00u   /* the Copper's WAIT-forever */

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
    seed16(m, R0586_PARK, 0xFFFFu);
    seed16(m, R0586_PARK + 2u, 0xFFFEu);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCH, 0x0000u);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(R0586_PARK & 0xFFFEu));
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

/* A ROM image of `size` bytes whose first eight bytes are the reset vector (ssp, pc). */
static inline void rom_vectors(unsigned char *img, uint32_t ssp, uint32_t pc)
{
    img[0] = (unsigned char)(ssp >> 24); img[1] = (unsigned char)(ssp >> 16); img[2] = (unsigned char)(ssp >> 8); img[3] = (unsigned char)ssp;
    img[4] = (unsigned char)(pc >> 24); img[5] = (unsigned char)(pc >> 16); img[6] = (unsigned char)(pc >> 8); img[7] = (unsigned char)pc;
}

static inline void rom_word(unsigned char *img, uint32_t off, uint16_t w)
{
    img[off] = (unsigned char)(w >> 8);
    img[off + 1u] = (unsigned char)w;
}

/* A reset machine whose reset vector is (ssp, pc), the overlay dismissed (R0563's machine_reset_dismissing_overlay). */
static inline am_status_t reset_to(am_machine_t *m, uint32_t ssp, uint32_t pc)
{
    unsigned char v[8];
    am_status_t status;

    rom_vectors(v, ssp, pc);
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

#endif /* R0586_COMMON_H */
