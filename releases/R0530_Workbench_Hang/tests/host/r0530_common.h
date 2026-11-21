/*
 * r0530_common.h - R0530's shared test fixture (ADR-0023 Amendment A1, spec specs/irq_level.md).
 *
 * Included by test_irq_level.c, test_irq_chain.c and test_irq_copper.c, each built TWICE from one source: once against
 * aminds_machine (the new machine) and once against aminds_reference (the corrected Frozen Reference). The two targets differ
 * only in the library they link, so every expectation below is an expectation of BOTH trees at once, derived from A1, never
 * from a run.
 *
 * It includes R0462's host harness (compose, wr8, wr16, rd8, elapse, CHECK, the CIAB_* and INTREQ names) and adds what the
 * harness does not carry: the CIA-A register macros, INTENA and INTREQR, a 16-bit bus read, the level Paula presents and a
 * whole-machine equality that compiles against both trees (the Reference has no am_paula).
 */
#ifndef R0530_COMMON_H
#define R0530_COMMON_H

#include "../../../R0462_Drive_And_Medium/tests/host/drive_host_harness.h"

#if defined(__has_include)
#  if __has_include("aminds/am_paula.h")
#    include "aminds/am_paula.h"
#    define R0530_HAVE_PAULA 1
#  endif
#endif

#define INTENA    CUSTOM(0x09Au)
#define INTREQR   CUSTOM(0x01Eu)
#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))

/* R0462's harness declares g_medium and g_machine for the suites that use them; these three do not, and -Werror (unused
 * variable) is the repository's standing flag - so they are referenced here, by a function nothing needs to call. */
static inline void r0530_reference_harness_statics(void)
{
    (void)&g_machine;
    (void)&g_medium;
}

#define BIT_PORTS  0x0008u
#define BIT_EXTER  0x2000u

#ifdef R0530_TREE_REFERENCE
#  define R0530_TREE "Frozen Reference (corrected)"
#else
#  define R0530_TREE "new machine"
#endif

static inline uint16_t rd16(am_machine_t *m, uint32_t address)
{
    uint16_t value = 0xEEEEu;

    (void)am_memory_read16(&m->memory, address, &value);
    return value;
}

/* The level Paula presents, through the accessor the boundary poll uses (am_machine.c). */
static inline uint8_t level_of(const am_machine_t *m)
{
    uint8_t level = 0xFFu;

    if (am_chipset_ipl(&m->chipset, &level) != AM_OK) {
        return 0xFFu;
    }
    return level;
}

/* One CIA and the INTREQ bit and level it is wired to (ADR-0023 D5: CIA-A -> INT2* -> bit 3, level 2;
 * CIA-B -> INT6* -> bit 13, level 6). */
typedef struct {
    const char *name;
    int         is_b;
    uint16_t    bit;
    uint16_t    intena;       /* INTENA SET write: INTEN + the bit */
    uint8_t     level;
} side_t;

static const side_t SIDE_A = { "CIA-A / PORTS / level 2", 0, BIT_PORTS, 0xC008u, 2u };
static const side_t SIDE_B = { "CIA-B / EXTER / level 6", 1, BIT_EXTER, 0xE000u, 6u };

static inline uint32_t side_reg(const side_t *s, unsigned reg)
{
    return s->is_b ? CIAB_REG(reg) : CIAA_REG(reg);
}

static inline uint8_t line_of(const am_machine_t *m, const side_t *s)
{
    return s->is_b ? m->chipset.cia_b.irq_line : m->chipset.cia_a.irq_line;
}

static inline uint8_t prev_of(const am_machine_t *m, const side_t *s)
{
    return s->is_b ? m->chipset.irq_prev_b : m->chipset.irq_prev_a;
}

/* The state in which the situation of a test is KNOWN to have been produced, not assumed: the bit's state, as the chipset
 * holds it. */
static inline int bit_set(const am_machine_t *m, const side_t *s)
{
    return (m->chipset.intreq & s->bit) != 0u;
}

/* Timer B as the chain Gate 0 traced: the CIA's ICR mask := timer B; CRB RUNMODE (one-shot) without START; then TBLO and TBHI -
 * "a write to timer-high will transfer the timer latch to the counter and initiate counting regardless of the start bit"
 * (node0137), the idiom test_machine_interrupts.c uses for timer A. */
static inline void arm_tb(am_machine_t *m, const side_t *s, uint8_t count)
{
    wr8(m, side_reg(s, AM_CIA_REG_ICR), (uint8_t)(0x80u | AM_CIA_ICR_TB));
    wr8(m, side_reg(s, AM_CIA_REG_CRB), AM_CIA_CR_RUNMODE);
    wr8(m, side_reg(s, AM_CIA_REG_TBLO), count);
    wr8(m, side_reg(s, AM_CIA_REG_TBHI), 0x00u);
}

static inline void restart_tb(am_machine_t *m, const side_t *s, uint8_t count)
{
    wr8(m, side_reg(s, AM_CIA_REG_TBLO), count);
    wr8(m, side_reg(s, AM_CIA_REG_TBHI), 0x00u);
}

/* One colour clock at a time until the line is asserted; returns the colour clocks spent, 0 if it never fell in the budget. */
static inline uint32_t run_until_line(am_machine_t *m, const side_t *s, uint32_t budget)
{
    uint32_t spent;

    for (spent = 1u; spent <= budget; spent++) {
        if (!elapse(m, 1u)) {
            return 0u;
        }
        if (line_of(m, s) != 0u) {
            return spent;
        }
    }
    return 0u;
}

/* Whole-machine equality, the repository's machine_state_equal pattern (test_machine_interrupts.c), restricted to what both
 * trees carry. The chipset's memcmp covers intena/intreq/ipl/irq_prev_* for free. */
static inline int machine_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) { return 0; }
    if (a->memory.overlay != b->memory.overlay) { return 0; }
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) { return 0; }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) { return 0; }
#ifdef R0530_HAVE_PAULA
    /* the new machine: the repository's own predicates (the chipset is no longer a flat memcmp there) */
    if (!am_chipset_state_equal(&a->chipset, &b->chipset)) { return 0; }
    if (!am_paula_state_equal(&a->paula, &b->paula)) { return 0; }
#else
    /* the Frozen Reference: its chipset has no pointer, so the flat compare of ADR-0022 D2 is the whole of it */
    if (memcmp(&a->chipset, &b->chipset, sizeof(a->chipset)) != 0) { return 0; }
#endif
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) { return 0; }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) { return 0; }
    if (a->bus.prev_ipl != b->bus.prev_ipl) { return 0; }
    if (a->bus.external_ipl != b->bus.external_ipl) { return 0; }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck) { return 0; }   /* R0563 (ADR-0023 A2, G2 C-3): both trees carry the sample point */
    if (a->bus.cpu_req_end != b->bus.cpu_req_end) { return 0; }
    return 1;
}

/* A composed PAL A500 with INTENA set to the side's enable (INTEN + the bit). */
static inline int fixture(am_machine_t *m, const side_t *s)
{
    if (!compose(m, &am_machine_profile_a500_pal)) {
        return 0;
    }
    wr16(m, INTENA, s->intena);
    return 1;
}

#endif /* R0530_COMMON_H */
