/*
 * R0563 - Eon's missing wolf head and lower bird flock: a level change made by a register write reaches the 68000's sample
 * 3 colour clocks later (ADR-0023 Amendment A2, convention CC-41, RATIFIED by Francesco 2026-11-18: "ratifico, tutte a
 * (Recommended)"; the specification docs/gate1/spec_rev2.md section 5).
 *
 * ONE SOURCE BUILT TWICE, as R0530's tests are: against aminds_machine (test_ipl_write_latency) and, with
 * R0563_TREE_REFERENCE, against aminds_reference (test_ipl_write_latency_ref). The rule must hold in both trees; nothing below
 * depends on which one is linked.
 *
 * THE CASES (spec section 5; "t_w" is the chipset's own stamp of the write, m.chipset.ipl_clock read AFTER the write):
 *   T1   a CPU write that raises the level is not seen at the writing instruction's boundary, and is at the next
 *   T2   a CPU write that lowers it (the Disable race): the old level is still taken at the next boundary
 *   T3   a stopped CPU wakes at t_w + 3, not before (a write while stopped: the Copper's place, here a direct write)
 *   T4   a chipset event inside the window is NOT masked (the designed rule against the research candidate)
 *   T5   an enable written in the window holds the level, not the event (D-A2.5)
 *   T6   the unit: rise and fall at the chipset
 *   T7   reset clears the window (chipset half) and the bus fields (bus half)
 *   T8   overlapping writes merge (D-A2.4)
 *   T9   the same-bit residual (D-A2.4)
 *   T10  the Copper writer, swept over 8 WAIT offsets: entry at the first poll whose sample is >= t_w + 3
 *   T11  the direct-mode AUDxDAT entry
 *   T12  a stale request is not used (time moved between steps)
 *   T13  a window is not retired by the clock (G2 C-1): unit form, and the machine form swept (a Copper write between
 *        the CPU's write and the poll)
 *   T14  the clock invariant ipl_clock == timing.cck at the end of every step, a RESET instruction included
 *   T-EQ state equality sees the window and the bus fields, and the window state is canonical after the retire
 *
 * FAIL-FIRST (G2 C-8 (b)): T1-T6, T8-T11, T13 and T-EQ must FAIL on the unchanged trees. T7's bus half, T12 and T14 are
 * REGRESSION GUARDS (they pass before and after; a mutant must break them). On the unchanged trees the new functions and
 * fields do not exist; the fail-first build defines R0563_BASE_STUB, which supplies what the unchanged rule presents: every
 * sample sees the eager level (am_chipset_ipl), the poll records nothing, and the new fields read 0 (t_w falls back to
 * timing.cck, the CCK the write took effect at). The stub is for that one measured run and is never built by CMake.
 *
 * Every assertion a mutant must fail is printed "*** T<n>" so that mutate_ipl_write_latency.sh can match it.
 *
 * TRACE MODE (G2 C-9): `test_ipl_write_latency trace <case>` prints one line per step for the case and nothing else; the
 * two trees' outputs are compared byte for byte by run_ipl_diff.sh. Cases: T1 T2 T3 T6 T8 T13 RND1 RND2 RND3.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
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

#ifdef R0563_TREE_REFERENCE
#define TREE_NAME "the FROZEN REFERENCE tree (corrected)"
#else
#define TREE_NAME "the machine tree"
#if defined(__has_include)
#if __has_include("aminds/am_paula.h")
#include "aminds/am_paula.h"
#define R0563_HAVE_PAULA 1
#endif
#endif
#endif

static int g_failures = 0;
static int g_checks = 0;
static int g_quiet = 0;   /* trace mode prints only the trace */

#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { \
            if (!g_quiet) { printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); } \
        } else { \
            if (!g_quiet) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } \
            g_failures++; \
        } \
    } while (0)

/* ---------------------------------------------------------------- the stub of the fail-first run, and the accessors */
#ifdef R0563_BASE_STUB
static am_status_t am_chipset_ipl_at(const am_chipset_t *c, uint64_t s, uint8_t *l) { (void)s; return am_chipset_ipl(c, l); }
static am_status_t am_chipset_ipl_polled(am_chipset_t *c, uint64_t p) { (void)c; (void)p; return AM_OK; }
static uint64_t f_clock(const am_machine_t *m) { return m->timing.cck; }
static uint64_t f_until(const am_machine_t *m) { (void)m; return 0u; }
static uint64_t f_poll(const am_machine_t *m) { (void)m; return 0u; }
static uint16_t f_rqm(const am_machine_t *m) { (void)m; return 0u; }
static uint16_t f_rqo(const am_machine_t *m) { (void)m; return 0u; }
static uint16_t f_enm(const am_machine_t *m) { (void)m; return 0u; }
static uint16_t f_eno(const am_machine_t *m) { (void)m; return 0u; }
static uint64_t f_req(const am_machine_t *m) { (void)m; return 0u; }
static uint64_t f_end(const am_machine_t *m) { (void)m; return 0u; }
static void set_req(am_machine_t *m, uint64_t v) { (void)m; (void)v; }
static void set_end(am_machine_t *m, uint64_t v) { (void)m; (void)v; }
#define HAVE_RULE 0
#else
static uint64_t f_clock(const am_machine_t *m) { return m->chipset.ipl_clock; }
static uint64_t f_until(const am_machine_t *m) { return m->chipset.ipl_hold_until; }
static uint64_t f_poll(const am_machine_t *m) { return m->chipset.ipl_poll_cck; }
static uint16_t f_rqm(const am_machine_t *m) { return m->chipset.ipl_wr_req_mask; }
static uint16_t f_rqo(const am_machine_t *m) { return m->chipset.ipl_wr_req_old; }
static uint16_t f_enm(const am_machine_t *m) { return m->chipset.ipl_wr_ena_mask; }
static uint16_t f_eno(const am_machine_t *m) { return m->chipset.ipl_wr_ena_old; }
static uint64_t f_req(const am_machine_t *m) { return m->bus.cpu_req_cck; }
static uint64_t f_end(const am_machine_t *m) { return m->bus.cpu_req_end; }
static void set_req(am_machine_t *m, uint64_t v) { m->bus.cpu_req_cck = v; }
static void set_end(am_machine_t *m, uint64_t v) { m->bus.cpu_req_end = v; }
#define HAVE_RULE 1
#endif
#define L_CCK 3u   /* CC-41's L, restated here so the test states the number it asserts */

/* ---------------------------------------------------------------- the harness (test_machine_interrupts.c's, copied) */
#define REG_INTENA    0x00DFF09Au
#define REG_INTREQ    0x00DFF09Cu
#define REG_AUD0DAT   0x00DFF0AAu
#define PROGRAM_BASE  0x00000100u
#define HANDLER_BASE  0x00000200u
#define HANDLER_FOR(level)  (HANDLER_BASE + ((uint32_t)(level) * 16u))
#define INITIAL_SSP   0x00000300u
#define SLED          0x00004000u   /* a long NOP run for the sweeps */
#define LIST          0x00001000u   /* a Copper list */
#define OP_NOP        AM_CPU_OPCODE_NOP
#define OP_EXG_D0_D1  0xC141u       /* EXG D0,D1: 6 clocks, one bus cycle - an idle CCK at the end */
#define OP_RESET      0x4E70u
#define OP_STOP       0x4E72u
#define OP_RTE        0x4E73u
#define OP_JMP_ABSL   0x4EF9u
#define OP_MOVEW_IMM_ABSL 0x33FCu   /* move.w #imm,(xxx).L - 8 bytes */
#define OP_BRA_W      0x6000u

static am_machine_t g_m, g_a, g_b;

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static am_status_t bus_write16(am_machine_t *m, uint32_t address, uint16_t value)
{
    return am_memory_write16(&m->memory, address, value);   /* the timed path: a CPU bus cycle, as the harness's */
}

static void put_move_imm_abs(am_machine_t *m, uint32_t at, uint16_t imm, uint32_t addr)
{
    seed_word(m, at, OP_MOVEW_IMM_ABSL);
    seed_word(m, at + 2u, imm);
    seed_word(m, at + 4u, (uint16_t)(addr >> 16));
    seed_word(m, at + 6u, (uint16_t)addr);
}

static void nops(am_machine_t *m, uint32_t at, unsigned n)
{
    unsigned i;

    for (i = 0u; i < n; i++) {
        seed_word(m, at + 2u * i, OP_NOP);
    }
}

static uint8_t eager(const am_machine_t *m)
{
    uint8_t level = 0xFFu;

    if (am_chipset_ipl(&m->chipset, &level) != AM_OK) {
        return 0xFFu;
    }
    return level;
}

static uint8_t at(const am_machine_t *m, uint64_t sample)
{
    uint8_t level = 0xEEu;

    if (am_chipset_ipl_at(&m->chipset, sample, &level) != AM_OK) {
        return 0xEEu;
    }
    return level;
}

static void poll_here(am_machine_t *m)
{
    (void)am_chipset_ipl_polled(&m->chipset, m->timing.cck);
}

/* The sample the next poll will take: D-A2.2's definition, from the fields. */
static uint64_t next_sample(const am_machine_t *m)
{
    return (f_end(m) == m->timing.cck) ? f_req(m) : m->timing.cck;
}

static uint8_t mask_of(const am_machine_t *m)
{
    return (uint8_t)((m->cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT);
}

/* Every autovector points at its own handler: MOVE.W #$3FFF,INTREQ (clear every request) then RTE - ten bytes of sixteen. */
static void seed_machine(am_machine_t *m)
{
    uint8_t level;

    memset(m, 0, sizeof(*m));
    (void)am_machine_init(m);
    for (level = 1u; level <= 7u; level++) {
        (void)am_memory_storage_write32(&m->memory, (uint32_t)(24u + level) * 4u, HANDLER_FOR(level));
        put_move_imm_abs(m, HANDLER_FOR(level), 0x3FFFu, REG_INTREQ);
        seed_word(m, HANDLER_FOR(level) + 8u, OP_RTE);
        seed_word(m, HANDLER_FOR(level) + 10u, OP_NOP);
    }
}

static am_status_t machine_reset_dismissing_overlay(am_machine_t *m)
{
    unsigned char v[8];
    am_status_t status;

    v[0] = (unsigned char)(INITIAL_SSP >> 24); v[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    v[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu); v[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    v[4] = (unsigned char)(PROGRAM_BASE >> 24); v[5] = (unsigned char)((PROGRAM_BASE >> 16) & 0xFFu);
    v[6] = (unsigned char)((PROGRAM_BASE >> 8) & 0xFFu); v[7] = (unsigned char)(PROGRAM_BASE & 0xFFu);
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

/* A machine whose first step lowered the mask to 0 (MOVE #$2000,SR); pc at PROGRAM_BASE + 4. */
static int compose_with_mask_zero(am_machine_t *m)
{
    seed_machine(m);
    seed_word(m, PROGRAM_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(m, PROGRAM_BASE + 2u, 0x2000u);
    nops(m, PROGRAM_BASE + 4u, 4u);
    if (machine_reset_dismissing_overlay(m) != AM_OK) {
        return 0;
    }
    return am_machine_step(m) == AM_OK && mask_of(m) == 0u && m->cpu.pc == PROGRAM_BASE + 4u;
}

static int elapse(am_machine_t *m, uint32_t n)
{
    return am_bus_elapse(&m->bus, n, &m->memory) == AM_OK;
}

static int to_beam(am_machine_t *m, uint16_t v, uint16_t h)
{
    uint32_t guard = 200000u;

    if (am_bus_settle(&m->bus, &m->memory) != AM_OK) {
        return 0;
    }
    while (!(m->timing.vpos == v && m->timing.hpos == h)) {
        if (guard-- == 0u || !elapse(m, 1u)) {
            return 0;
        }
    }
    return 1;
}

static void chip_write(am_machine_t *m, uint8_t reg, uint16_t value)
{
    (void)am_chipset_custom_write(&m->chipset, reg, value);   /* untimed, at the current ipl_clock: the Copper's place */
}

/* Whole-machine equality, the repository's machine_state_equal pattern (R0407's predicate rule), restricted to what both
 * trees carry; the bus is compared field by field, so R0563's two fields are named (G2 C-3). */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) { return 0; }
    if (a->memory.overlay != b->memory.overlay) { return 0; }
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) { return 0; }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) { return 0; }
#ifdef R0563_HAVE_PAULA
    if (!am_chipset_state_equal(&a->chipset, &b->chipset)) { return 0; }
    if (!am_paula_state_equal(&a->paula, &b->paula)) { return 0; }
#else
    if (memcmp(&a->chipset, &b->chipset, sizeof(a->chipset)) != 0) { return 0; }
#endif
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) { return 0; }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) { return 0; }
    if (a->bus.prev_ipl != b->bus.prev_ipl) { return 0; }
    if (a->bus.external_ipl != b->bus.external_ipl) { return 0; }
    if (f_req(a) != f_req(b)) { return 0; }   /* R0563 (ADR-0023 A2, G2 C-3) */
    if (f_end(a) != f_end(b)) { return 0; }   /* R0563 */
    return 1;
}

static int chipset_equal(const am_machine_t *a, const am_machine_t *b)
{
#ifdef R0563_HAVE_PAULA
    return am_chipset_state_equal(&a->chipset, &b->chipset);
#else
    return memcmp(&a->chipset, &b->chipset, sizeof(a->chipset)) == 0;
#endif
}

/* ---------------------------------------------------------------- the bus trace: the request CCK, tree-independently */
#define TRACE_CAP 4096u
static am_bus_trace_record_t g_rec[TRACE_CAP];
static am_bus_trace_t g_tr;

/* The request CCK of the last CPU bus cycle the trace holds: the transfer CCK less the CCK spent denied (each denial costs
 * one CCK, am_bus.c (3)). ESYNC cycles are never traced in these cases; one returns UINT64_MAX so a check can see it. */
static uint64_t trace_last_request(void)
{
    uint32_t i = g_tr.count;

    while (i > 0u) {
        const am_bus_trace_record_t *r = &g_rec[i - 1u];

        if (r->kind == (uint8_t)AM_BUS_TRACE_CYCLE) {
            if (r->cls == (uint8_t)AM_BUS_ACCESS_ESYNC) {
                return UINT64_MAX;
            }
            return r->cck - (uint64_t)r->waits - (uint64_t)r->steal_wait;
        }
        i--;
    }
    return UINT64_MAX;
}

/* The CCK of the last CPU write to `address` in the trace, or UINT64_MAX. */
static uint64_t trace_last_write_to(uint32_t address)
{
    uint32_t i = g_tr.count;

    while (i > 0u) {
        const am_bus_trace_record_t *r = &g_rec[i - 1u];

        if (r->kind == (uint8_t)AM_BUS_TRACE_CYCLE && r->is_write && r->address == address) {
            return r->cck;
        }
        i--;
    }
    return UINT64_MAX;
}

static void trace_on(am_machine_t *m)
{
    memset(&g_tr, 0, sizeof g_tr);
    (void)am_bus_trace_attach(&m->bus, &g_tr, g_rec, TRACE_CAP);
}

static void trace_clear(void)
{
    g_tr.count = 0u;
}

/* ---------------------------------------------------------------- the trace mode's line */
static unsigned long g_trace_step = 0u;

static void trace_line(const am_machine_t *m)
{
    printf("%lu pc=%06X sr=%04X cck=%llu eager=%u held=%u until=%llu poll=%llu rq=%04X/%04X en=%04X/%04X req=%llu end=%llu"
           " intreq=%04X intena=%04X\n",
           g_trace_step++, (unsigned)m->cpu.pc, (unsigned)m->cpu.sr, (unsigned long long)m->timing.cck,
           (unsigned)eager(m), (unsigned)at(m, next_sample(m)), (unsigned long long)f_until(m),
           (unsigned long long)f_poll(m), (unsigned)f_rqm(m), (unsigned)f_rqo(m), (unsigned)f_enm(m), (unsigned)f_eno(m),
           (unsigned long long)f_req(m), (unsigned long long)f_end(m), (unsigned)m->chipset.intreq,
           (unsigned)m->chipset.intena);
}

static int g_tracing = 0;
static am_status_t step(am_machine_t *m)
{
    am_status_t s = am_machine_step(m);

    if (g_tracing) {
        trace_line(m);
    }
    return s;
}

/* ================================================================ T1 */
static void t1_cpu_rise(void)
{
    uint32_t pc0;
    unsigned k;
    uint64_t tw;

    if (!g_quiet) printf("T1 - a CPU write that raises the level (move.w #$8004,INTREQ, Eon's instruction)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes with the mask at 0");
    pc0 = g_m.cpu.pc;
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    nops(&g_m, pc0, 3u);
    put_move_imm_abs(&g_m, pc0 + 6u, 0x8004u, REG_INTREQ);
    nops(&g_m, pc0 + 14u, 8u);
    for (k = 0u; k < 3u; k++) {
        (void)step(&g_m);
    }
    CHECK(g_m.cpu.pc == pc0 + 6u, "three NOPs ran: pc at the move (%06X)", (unsigned)g_m.cpu.pc);
    trace_on(&g_m);
    (void)step(&g_m);
    (void)am_bus_trace_detach(&g_m.bus);
    tw = trace_last_write_to(REG_INTREQ);   /* the write's transfer CCK (the chipset's stamp has moved on by the step's end) */
    CHECK(eager(&g_m) == 1u && g_m.cpu.pc == pc0 + 14u,
          "after the move Paula derives level 1 at once (eager %u) and pc is past it (%06X)", eager(&g_m), (unsigned)g_m.cpu.pc);
    if (HAVE_RULE) {
        CHECK(f_until(&g_m) == tw + L_CCK, "the window ends at t_w + 3 (t_w %llu, until %llu)",
              (unsigned long long)tw, (unsigned long long)f_until(&g_m));
        CHECK(next_sample(&g_m) < tw + L_CCK,
              "the next poll samples the request CCK of the move's last bus cycle, %llu, inside the window",
              (unsigned long long)next_sample(&g_m));
    }
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == pc0 + 16u,
          "*** T1: the writing instruction's own boundary does NOT take the interrupt: one NOP more ran (pc %06X, want %06X)",
          (unsigned)g_m.cpu.pc, (unsigned)(pc0 + 16u));
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == HANDLER_FOR(1u),
          "*** T1: the next boundary takes it: pc is the level-1 handler (%06X)", (unsigned)g_m.cpu.pc);
}

/* ================================================================ T2 */
static void t2_cpu_fall(void)
{
    uint32_t pc0;
    unsigned k;

    if (!g_quiet) printf("T2 - a CPU write that lowers the level (the Disable, INTENA := $4000): the race\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    pc0 = g_m.cpu.pc;
    g_m.cpu.sr = (uint16_t)(g_m.cpu.sr | AM_CPU_SR_IPL_MASK);   /* mask 7: SOFT pends, not taken */
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    (void)bus_write16(&g_m, REG_INTREQ, 0x8004u);
    nops(&g_m, pc0, 3u);
    put_move_imm_abs(&g_m, pc0 + 6u, 0x4000u, REG_INTENA);
    nops(&g_m, pc0 + 14u, 8u);
    for (k = 0u; k < 3u; k++) {
        (void)step(&g_m);
    }
    (void)step(&g_m);   /* the Disable */
    CHECK(eager(&g_m) == 0u && g_m.cpu.pc == pc0 + 14u, "after the Disable Paula derives 0 at once (eager %u)", eager(&g_m));
    g_m.cpu.sr = (uint16_t)(g_m.cpu.sr & (uint16_t)~AM_CPU_SR_IPL_MASK);   /* mask 0 between steps */
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == HANDLER_FOR(1u),
          "*** T2: the next boundary still takes level 1 (pc %06X): the fall is held until t_w + 3 (R4 a, the declared race)",
          (unsigned)g_m.cpu.pc);
}

/* ================================================================ T3 */
static void t3_stop_wake(void)
{
    uint32_t pc0;
    uint64_t tw, start = 0u;
    unsigned steps = 0u, entered_on = 0u;

    if (!g_quiet) printf("T3 - a stopped CPU wakes at t_w + 3 (his Q2 a)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    pc0 = g_m.cpu.pc;
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    seed_word(&g_m, pc0, OP_STOP);
    seed_word(&g_m, pc0 + 2u, 0x2000u);
    nops(&g_m, pc0 + 4u, 8u);
    (void)step(&g_m);
    CHECK(g_m.cpu.stopped != 0 && mask_of(&g_m) == 0u, "STOP #$2000 ran: the CPU is stopped with mask 0");
    (void)am_bus_settle(&g_m.bus, &g_m.memory);
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x8004u);   /* the only writer while stopped is the Copper */
    tw = f_clock(&g_m);
    CHECK(eager(&g_m) == 1u, "the write raised Paula's level at once (eager %u, t_w %llu)", eager(&g_m), (unsigned long long)tw);
    while (steps < 12u) {
        start = g_m.timing.cck;
        (void)step(&g_m);
        steps++;
        if (g_m.cpu.pc == HANDLER_FOR(1u)) {
            entered_on = steps;
            break;
        }
    }
    CHECK(entered_on > 1u, "*** T3: the step that starts at t_w does not wake the CPU (woken on step %u)", entered_on);
    CHECK(entered_on != 0u && start == tw + L_CCK,
          "*** T3: the CPU wakes on the step that starts at t_w + 3 = %llu (that step started at %llu, step %u)",
          (unsigned long long)(tw + L_CCK), (unsigned long long)start, entered_on);
}

/* ================================================================ T4 */
static void t4_event_not_masked(void)
{
    uint64_t t;

    if (!g_quiet) printf("T4 - a chipset event inside the window is NOT masked (the designed rule, not the candidate's)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_VERTB | AM_CHIPSET_INT_SOFT));
    CHECK(elapse(&g_m, 10u) && to_beam(&g_m, 311u, 225u), "the beam is at (311, 225), two colour clocks before the wrap");
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_SOFT));
    t = f_clock(&g_m);
    CHECK(elapse(&g_m, 1u) && (g_m.chipset.intreq & AM_CHIPSET_INT_VERTB) == 0u, "t_w + 1: VERTB not yet latched");
    CHECK(at(&g_m, t + 1u) == 0u, "*** T4: at t_w + 1 the sample sees 0 (SOFT is the write's, hidden; got %u)", at(&g_m, t + 1u));
    CHECK(elapse(&g_m, 1u) && (g_m.chipset.intreq & AM_CHIPSET_INT_VERTB) != 0u, "t_w + 2: the frame wrap latched VERTB");
    CHECK(at(&g_m, t + 2u) == 3u,
          "*** T4: at t_w + 2 the sample sees VERTB's level 3 at once - the event is not held by the write's window (got %u)",
          at(&g_m, t + 2u));
    CHECK(at(&g_m, t + 3u) == 3u, "*** T4: and at t_w + 3, 3 (got %u)", at(&g_m, t + 3u));
}

/* ================================================================ T5 */
static void t5_enable_in_window(void)
{
    uint64_t t;

    if (!g_quiet) printf("T5 - an enable written in the window holds the level, not the event (D-A2.5)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    CHECK(to_beam(&g_m, 311u, 225u), "the beam is at (311, 225)");
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_VERTB));
    t = f_clock(&g_m);
    CHECK(elapse(&g_m, 2u) && (g_m.chipset.intreq & AM_CHIPSET_INT_VERTB) != 0u && eager(&g_m) == 3u,
          "VERTB latched two colour clocks later; Paula derives 3 (eager %u)", eager(&g_m));
    CHECK(at(&g_m, t + 2u) == 0u, "*** T5: at t_w + 2 the sample sees 0: the enable is the write's and is held (got %u)",
          at(&g_m, t + 2u));
    CHECK(at(&g_m, t + 3u) == 3u, "*** T5: at t_w + 3, 3 (got %u)", at(&g_m, t + 3u));
}

/* ================================================================ T6 */
static void t6_unit(void)
{
    uint64_t t;

    if (!g_quiet) printf("T6 - the unit: rise and fall at the chipset (timed writes)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    CHECK(elapse(&g_m, 10u), "ten colour clocks pass");
    poll_here(&g_m);
    (void)bus_write16(&g_m, REG_INTREQ, 0x8004u);
    t = f_clock(&g_m);
    CHECK(eager(&g_m) == 1u, "rise: Paula derives 1 at once");
    CHECK(at(&g_m, t) == 0u && at(&g_m, t + 2u) == 0u,
          "*** T6: rise: samples at t_w and t_w + 2 see 0 (got %u, %u)", at(&g_m, t), at(&g_m, t + 2u));
    CHECK(at(&g_m, t + 3u) == 1u, "*** T6: rise: the sample at t_w + 3 sees 1 (got %u)", at(&g_m, t + 3u));
    CHECK(elapse(&g_m, 10u), "ten colour clocks pass");
    poll_here(&g_m);
    (void)bus_write16(&g_m, REG_INTENA, 0x4000u);
    t = f_clock(&g_m);
    CHECK(eager(&g_m) == 0u, "fall: Paula derives 0 at once");
    CHECK(at(&g_m, t + 2u) == 1u, "*** T6: fall: the sample at t_w + 2 still sees 1 (got %u)", at(&g_m, t + 2u));
    CHECK(at(&g_m, t + 3u) == 0u, "*** T6: fall: the sample at t_w + 3 sees 0 (got %u)", at(&g_m, t + 3u));
}

/* ================================================================ T7 */
static void t7_reset(void)
{
    uint64_t t, s;

    if (!g_quiet) printf("T7 - reset clears the window and the bus fields\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    CHECK(elapse(&g_m, 10u), "ten colour clocks pass");
    poll_here(&g_m);
    (void)bus_write16(&g_m, REG_INTREQ, 0x8004u);
    t = f_clock(&g_m);
    CHECK(!HAVE_RULE || (f_rqm(&g_m) != 0u && f_until(&g_m) == t + L_CCK), "*** T7: a window is open (until %llu)",
          (unsigned long long)f_until(&g_m));
    (void)am_chipset_reset(&g_m.chipset);
    CHECK(at(&g_m, t) == 0u && at(&g_m, 0u) == 0u, "*** T7: after am_chipset_reset every sample sees 0 (got %u)", at(&g_m, t));
    CHECK(f_clock(&g_m) == 0u && f_until(&g_m) == 0u && f_poll(&g_m) == 0u && f_rqm(&g_m) == 0u && f_rqo(&g_m) == 0u
              && f_enm(&g_m) == 0u && f_eno(&g_m) == 0u,
          "*** T7: the seven chipset fields are zero");
    /* the bus half (a regression guard): a machine reset leaves no request and no stamp, so the first poll samples at its own CCK */
    CHECK(compose_with_mask_zero(&g_m), "a machine composes again");
    (void)bus_write16(&g_m, REG_INTREQ, 0x8004u);
    CHECK(machine_reset_dismissing_overlay(&g_m) == AM_OK, "am_machine_reset");
    s = next_sample(&g_m);
    CHECK(f_end(&g_m) == 0u, "*** T7: after am_machine_reset the step-end stamp is zero");
    CHECK(s == g_m.timing.cck, "*** T7: and the first poll's sample is its own CCK (%llu, cck %llu)",
          (unsigned long long)s, (unsigned long long)g_m.timing.cck);
}

/* ================================================================ T8 */
static void t8_merge(void)
{
    uint64_t t1, t2;

    if (!g_quiet) printf("T8 - overlapping writes merge (D-A2.4)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_SOFT | AM_CHIPSET_INT_PORTS));
    CHECK(elapse(&g_m, 10u), "ten colour clocks pass");
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_SOFT));
    t1 = f_clock(&g_m);
    CHECK(elapse(&g_m, 2u), "two colour clocks pass, no poll");
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_PORTS));
    t2 = f_clock(&g_m);
    CHECK(eager(&g_m) == 2u, "Paula derives 2 (t1 %llu, t2 %llu)", (unsigned long long)t1, (unsigned long long)t2);
    CHECK(at(&g_m, t1 + L_CCK) == 0u, "*** T8: at t1 + 3 the merged window still hides the first write (got %u)",
          at(&g_m, t1 + L_CCK));
    CHECK(at(&g_m, t2 + 2u) == 0u, "*** T8: at t2 + 2, 0 (got %u)", at(&g_m, t2 + 2u));
    CHECK(at(&g_m, t2 + L_CCK) == 2u, "*** T8: at t2 + 3 both effects together: 2 (got %u)", at(&g_m, t2 + L_CCK));
}

/* ================================================================ T9 */
static void t9_same_bit(void)
{
    uint64_t t;

    if (!g_quiet) printf("T9 - the same-bit residual: an event setting the window's own bit is read at the window's end\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_VERTB));
    CHECK(elapse(&g_m, 10u) && to_beam(&g_m, 311u, 225u), "the beam is at (311, 225)");
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_VERTB));
    t = f_clock(&g_m);
    CHECK(elapse(&g_m, 2u) && (g_m.chipset.intreq & AM_CHIPSET_INT_VERTB) != 0u && g_m.timing.vpos == 0u,
          "the frame wrap two colour clocks later latches VERTB again (beam at %u,%u)", g_m.timing.vpos, g_m.timing.hpos);
    CHECK(at(&g_m, t + 2u) == 0u, "*** T9: at t_w + 2 the sample sees 0: the event's bit is the write's bit (got %u)",
          at(&g_m, t + 2u));
    CHECK(at(&g_m, t + L_CCK) == 3u, "*** T9: at t_w + 3, 3 (got %u)", at(&g_m, t + L_CCK));
}

/* ================================================================ T10 and T13's machine form: the sweeps */
static void sled(am_machine_t *m, uint32_t pc0, unsigned n)
{
    unsigned i;

    seed_word(m, pc0, OP_JMP_ABSL);
    seed_word(m, pc0 + 2u, (uint16_t)(SLED >> 16));
    seed_word(m, pc0 + 4u, (uint16_t)SLED);
    for (i = 0u; i < n; i++) {
        seed_word(m, SLED + 2u * i, (i % 3u == 2u) ? OP_EXG_D0_D1 : OP_NOP);   /* mixed: requests on both parities */
    }
}

static void copper_list(am_machine_t *m, uint16_t vp, uint16_t hp, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, LIST + 0u, (uint16_t)(((vp & 0xFFu) << 8) | (hp & 0xFEu) | 1u));
    (void)am_memory_storage_write16(&m->memory, LIST + 2u, 0xFFFEu);
    (void)am_memory_storage_write16(&m->memory, LIST + 4u, 0x009Cu);    /* MOVE to INTREQ */
    (void)am_memory_storage_write16(&m->memory, LIST + 6u, value);
    (void)am_memory_storage_write16(&m->memory, LIST + 8u, 0xFFFFu);    /* WAIT forever */
    (void)am_memory_storage_write16(&m->memory, LIST + 10u, 0xFFFEu);
}

static void copper_arm(am_machine_t *m)
{
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((LIST >> 16) & 0x0007u));
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(LIST & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, (uint8_t)AM_CHIPSET_CUSTOM_COPJMP1);
    chip_write(m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON,
               (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN));
}

/* The Copper's write CCK for a list waiting at (vp, hp): a dry run of the same machine with no CPU step (the Copper
 * outranks the 68000, so the CPU never moves it), one colour clock at a time until the bit appears. */
static uint64_t copper_write_cck(uint16_t vp, uint16_t hp, uint16_t value, uint16_t bit, uint16_t intena)
{
    unsigned g = 0u;

    if (!compose_with_mask_zero(&g_b)) {
        return UINT64_MAX;
    }
    (void)bus_write16(&g_b, REG_INTENA, intena);
    (void)am_bus_settle(&g_b.bus, &g_b.memory);
    copper_list(&g_b, vp, hp, value);
    copper_arm(&g_b);
    while ((g_b.chipset.intreq & bit) == 0u) {
        if (++g > 40000u || !elapse(&g_b, 1u)) {
            return UINT64_MAX;
        }
    }
    return g_b.timing.cck;
}

static void t10_copper_sweep(void)
{
    unsigned off, k, deferred = 0u, cross_ok = 1u, tw_ok = 1u;
    const uint16_t vp = 40u, hp0 = 0x40u;

    if (!g_quiet) printf("T10 - the Copper writer (MOVE #$8004,INTREQ after a WAIT), swept over 8 WAIT offsets\n");
    for (off = 0u; off < 8u; off++) {
        uint16_t hp = (uint16_t)(hp0 + 2u * off);
        uint64_t tw = copper_write_cck(vp, hp, 0x8004u, AM_CHIPSET_INT_SOFT, 0xC004u);
        int entered = 0, polled_after = 0, early_poll_entered_not = 0, reached_not_entered = 0, entry_ok = 0;

        if (tw == UINT64_MAX || !compose_with_mask_zero(&g_m)) {
            CHECK(0, "offset %u: the scenario composes", off);
            continue;
        }
        (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
        (void)am_bus_settle(&g_m.bus, &g_m.memory);
        copper_list(&g_m, vp, hp, 0x8004u);
        copper_arm(&g_m);
        sled(&g_m, g_m.cpu.pc, 6000u);
        trace_on(&g_m);
        for (k = 0u; k < 20000u && !entered; k++) {
            uint64_t poll_cck = g_m.timing.cck;
            uint64_t s;

            if (HAVE_RULE) {
                s = next_sample(&g_m);
                if (k > 0u && f_end(&g_m) == poll_cck && trace_last_request() != f_req(&g_m)) {
                    cross_ok = 0u;   /* the bus's request CCK against the trace's */
                }
            } else {
                s = (k == 0u) ? poll_cck : trace_last_request();
            }
            trace_clear();
            (void)step(&g_m);
            if (HAVE_RULE && (f_rqm(&g_m) & AM_CHIPSET_INT_SOFT) != 0u && f_until(&g_m) != tw + L_CCK
                    && (g_m.chipset.intreq & AM_CHIPSET_INT_SOFT) != 0u && f_until(&g_m) != 0u) {
                tw_ok = 0u;      /* the window the Copper's write opened ends at the dry run's t_w + 3 */
            }
            if (tw > poll_cck) {
                continue;        /* this poll ran before the Copper's write */
            }
            if (g_m.cpu.pc == HANDLER_FOR(1u)) {
                entered = 1;
                entry_ok = (s >= tw + L_CCK);
            } else {
                polled_after = 1;
                if (s >= tw + L_CCK) {
                    reached_not_entered = 1;   /* a sample at or past the window's end that did not enter */
                } else {
                    early_poll_entered_not = 1;
                }
            }
        }
        (void)am_bus_trace_detach(&g_m.bus);
        if (early_poll_entered_not) {
            deferred++;
        }
        (void)polled_after;
        CHECK(entered && entry_ok && !reached_not_entered,
              "*** T10: offset %u (WAIT h=$%02X, t_w %llu): the entry is at the first poll after the write whose sample is"
              " >= t_w + 3", off, (unsigned)hp, (unsigned long long)tw);
    }
    CHECK(deferred > 0u, "*** T10: the sweep is not vacuous: at %u of 8 offsets a poll after the write sampled inside the"
          " window and did not enter, where the unchanged rule would have", deferred);
    if (HAVE_RULE) {
        CHECK(cross_ok, "the bus's cpu_req_cck equals the trace's request CCK (transfer CCK less denials) at every poll");
        CHECK(tw_ok, "the Copper's window ends at the dry run's t_w + 3 (the dry run finds the write's CCK)");
    }
}

/* ================================================================ T11 */
static void t11_auddat(void)
{
    uint32_t pc0;
    unsigned k;

    if (!g_quiet) printf("T11 - the direct-mode AUDxDAT entry (AUD0 idle, DMA off): move.w #0,AUD0DAT\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    pc0 = g_m.cpu.pc;
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_AUD0));
    nops(&g_m, pc0, 3u);
    put_move_imm_abs(&g_m, pc0 + 6u, 0x0000u, REG_AUD0DAT);
    nops(&g_m, pc0 + 14u, 8u);
    for (k = 0u; k < 3u; k++) {
        (void)step(&g_m);
    }
    (void)step(&g_m);
    CHECK(eager(&g_m) == 4u && g_m.cpu.pc == pc0 + 14u, "after the move Paula derives level 4 at once (eager %u)", eager(&g_m));
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == pc0 + 16u, "*** T11: the writing instruction's boundary does not take it (pc %06X)", (unsigned)g_m.cpu.pc);
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == HANDLER_FOR(4u), "*** T11: the next boundary takes level 4 (pc %06X)", (unsigned)g_m.cpu.pc);
}

/* ================================================================ T12 */
static void t12_stale(void)
{
    uint32_t pc0;

    if (!g_quiet) printf("T12 - a stale request is not used: time moved between steps (a regression guard)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    pc0 = g_m.cpu.pc;
    (void)bus_write16(&g_m, REG_INTENA, 0xC004u);
    nops(&g_m, pc0, 12u);
    (void)step(&g_m);
    (void)step(&g_m);
    (void)bus_write16(&g_m, REG_INTREQ, 0x8004u);
    CHECK(elapse(&g_m, 1000u), "the test advances the clock by 1,000 CCK between steps");
    CHECK(next_sample(&g_m) == g_m.timing.cck, "*** T12: the next poll samples its own CCK (the stamp no longer matches)");
    (void)step(&g_m);
    CHECK(g_m.cpu.pc == HANDLER_FOR(1u), "*** T12: the step enters at once (pc %06X)", (unsigned)g_m.cpu.pc);
}

/* ================================================================ T13 */
static void t13_not_retired_by_clock(void)
{
    uint64_t t1, t2, t0;
    unsigned off, cases_c1 = 0u, cases_between = 0u;
    const uint16_t vp = 40u, hp0 = 0x30u;

    if (!g_quiet) printf("T13 - a window is not retired by the clock (G2 C-1)\n");
    /* the unit form */
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    (void)bus_write16(&g_m, REG_INTENA, (uint16_t)(0xC000u | AM_CHIPSET_INT_SOFT | AM_CHIPSET_INT_BLIT));
    CHECK(elapse(&g_m, 10u), "ten colour clocks pass");
    poll_here(&g_m);
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_SOFT));
    t1 = f_clock(&g_m);
    CHECK(elapse(&g_m, 4u), "four colour clocks pass WITHOUT a poll");
    chip_write(&g_m, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, (uint16_t)(0x8000u | AM_CHIPSET_INT_BLIT));
    t2 = f_clock(&g_m);
    CHECK(t2 >= t1 + L_CCK, "the second write is at t1 + %llu >= t1 + 3", (unsigned long long)(t2 - t1));
    CHECK(at(&g_m, t1 + 2u) == 0u, "*** T13: a sample at t1 + 2 still sees 0: the first window was not dropped (got %u)",
          at(&g_m, t1 + 2u));
    CHECK(at(&g_m, t2 + 2u) == 0u, "*** T13: at t2 + 2, 0 (got %u)", at(&g_m, t2 + 2u));
    CHECK(at(&g_m, t2 + L_CCK) == 3u, "*** T13: at t2 + 3 both: 3 (got %u)", at(&g_m, t2 + L_CCK));

    /* the machine form (the reviewer's case): move.w #$8004,INTREQ with a Copper MOVE #$8040,INTREQ swept around it */
    t0 = copper_write_cck(vp, hp0, 0x8040u, AM_CHIPSET_INT_BLIT, 0xC044u);   /* the CPU's move is placed against offset 0 */
    for (off = 0u; off < 24u; off++) {
        uint16_t hp = (uint16_t)(hp0 + 2u * off);
        uint64_t tc = copper_write_cck(vp, hp, 0x8040u, AM_CHIPSET_INT_BLIT, 0xC044u);
        uint64_t tw = UINT64_MAX, poll_cck;
        uint32_t movepc;
        unsigned k;

        if (tc == UINT64_MAX || !compose_with_mask_zero(&g_m)) {
            CHECK(0, "offset %u composes", off);
            continue;
        }
        (void)bus_write16(&g_m, REG_INTENA, 0xC044u);
        (void)am_bus_settle(&g_m.bus, &g_m.memory);
        copper_list(&g_m, vp, hp, 0x8040u);
        copper_arm(&g_m);
        /* the sled runs to a fixed CCK (the same at every offset: the Copper's write is later), then the move */
        sled(&g_m, g_m.cpu.pc, 6000u);
        trace_on(&g_m);
        for (k = 0u; k < 20000u; k++) {
            if (g_m.timing.cck >= t0 + 8u) {
                break;
            }
            (void)step(&g_m);
        }
        movepc = g_m.cpu.pc;
        put_move_imm_abs(&g_m, movepc, 0x8004u, REG_INTREQ);
        trace_clear();
        (void)step(&g_m);   /* the move */
        tw = trace_last_write_to(REG_INTREQ);
        poll_cck = g_m.timing.cck;
        (void)step(&g_m);   /* the move's own boundary poll */
        (void)am_bus_trace_detach(&g_m.bus);
        if (tw == UINT64_MAX || !(tw <= tc && tc <= poll_cck)) {
            continue;   /* the Copper's write is not between the CPU's write and the poll at this offset */
        }
        cases_between++;
        if (tc >= tw + L_CCK) {
            cases_c1++;
        }
        CHECK(g_m.cpu.pc != HANDLER_FOR(1u) && g_m.cpu.pc != HANDLER_FOR(3u),
              "*** T13: offset %u (CPU write %llu, Copper write %llu, poll %llu): no entry at the writing instruction's"
              " boundary (pc %06X)", off, (unsigned long long)tw, (unsigned long long)tc, (unsigned long long)poll_cck,
              (unsigned)g_m.cpu.pc);
    }
    CHECK(cases_between > 0u && cases_c1 > 0u,
          "*** T13: the machine-form sweep reached %u offsets with the Copper's write between the CPU's write and the poll,"
          " %u of them at >= the CPU's write + 3 (G2 C-1's case)", cases_between, cases_c1);
}

/* ================================================================ T14 */
static void t14_invariant(void)
{
    uint32_t pc0, a;
    unsigned k, bad = 0u, steps_ok = 0u, i;

    if (!g_quiet) printf("T14 - the clock invariant ipl_clock == timing.cck at the end of every step (a regression guard)\n");
    CHECK(compose_with_mask_zero(&g_m), "a machine composes");
    pc0 = g_m.cpu.pc;
    seed_word(&g_m, pc0, OP_JMP_ABSL);
    seed_word(&g_m, pc0 + 2u, (uint16_t)(SLED >> 16));
    seed_word(&g_m, pc0 + 4u, (uint16_t)SLED);
    a = SLED;
    for (i = 0u; i < 6u; i++) {
        put_move_imm_abs(&g_m, a, 0xC004u, REG_INTENA); a += 8u;
        put_move_imm_abs(&g_m, a, 0x8004u, REG_INTREQ); a += 8u;
        nops(&g_m, a, 3u); a += 6u;
        put_move_imm_abs(&g_m, a, 0x0000u, REG_AUD0DAT); a += 8u;
        put_move_imm_abs(&g_m, a, 0x4000u, REG_INTENA); a += 8u;
        seed_word(&g_m, a, OP_EXG_D0_D1); a += 2u;
        if (i == 5u) {
            seed_word(&g_m, a, OP_RESET); a += 2u;   /* last: after it the overlay maps ROM over the program (node0171) */
        }
    }
    seed_word(&g_m, a, OP_BRA_W);
    seed_word(&g_m, a + 2u, (uint16_t)(SLED - (a + 2u)));
    for (k = 0u; k < 200u; k++) {
        if (step(&g_m) == AM_OK) {
            steps_ok++;
        }
        if (f_clock(&g_m) != g_m.timing.cck) {
            bad++;
        }
    }
    CHECK(steps_ok == 200u, "200 steps ran (NOPs, EXG, INTENA, INTREQ and AUD0DAT writes, interrupt entries, a RESET instruction)");
    CHECK(bad == 0u, "*** T14: ipl_clock == timing.cck at the end of every step (%u violations)", bad);
}

/* ================================================================ T-EQ */
static void teq(void)
{
    uint8_t l1, l2;

    if (!g_quiet) printf("T-EQ - state equality sees the window and the bus fields; the window is canonical after the retire\n");
    CHECK(compose_with_mask_zero(&g_a) && compose_with_mask_zero(&g_b), "two machines compose");
    CHECK(machine_state_equal(&g_a, &g_b), "fresh: equal");
    (void)bus_write16(&g_a, REG_INTENA, 0xC004u);
    (void)bus_write16(&g_b, REG_INTENA, 0xC004u);
    CHECK(elapse(&g_a, 10u) && elapse(&g_b, 10u), "both advance ten colour clocks");
    poll_here(&g_a);
    poll_here(&g_b);
    CHECK(chipset_equal(&g_a, &g_b), "same history, no window: the chipsets are equal");
    chip_write(&g_a, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x8004u);
    chip_write(&g_a, (uint8_t)AM_CHIPSET_CUSTOM_INTREQ, 0x0004u);
    CHECK(g_a.chipset.intreq == g_b.chipset.intreq, "A wrote SOFT set then clear: INTREQ is the same in both");
    CHECK(!chipset_equal(&g_a, &g_b), "*** T-EQ: while A's window is open the chipsets compare UNEQUAL");
    {
        static am_chipset_t before;   /* static: the Reference's chipset is 9 KB */

        memcpy(&before, &g_a.chipset, sizeof before);
        l1 = at(&g_a, g_a.timing.cck);
        l2 = at(&g_a, g_a.timing.cck + 10u);
        (void)at(&g_a, 0u);
        CHECK(l1 == l2 && memcmp(&before, &g_a.chipset, sizeof before) == 0,
              "*** T-EQ: am_chipset_ipl_at is a pure read: no byte of the chipset changes, whatever it is asked (M12)");
    }
    CHECK(elapse(&g_a, 4u) && elapse(&g_b, 4u), "both advance four colour clocks");
    poll_here(&g_a);
    poll_here(&g_b);
    CHECK(chipset_equal(&g_a, &g_b), "*** T-EQ: after a poll past the window's end the chipsets are EQUAL again (canonical zero)");
    /* the bus half */
    CHECK(machine_state_equal(&g_a, &g_b), "the whole machines are equal");
    set_req(&g_a, f_req(&g_a) + 1u);
    CHECK(!machine_state_equal(&g_a, &g_b), "*** T-EQ: machines differing only in cpu_req_cck compare unequal");
    set_req(&g_a, f_req(&g_b));
    set_end(&g_a, f_end(&g_a) + 1u);
    CHECK(!machine_state_equal(&g_a, &g_b), "*** T-EQ: machines differing only in cpu_req_end compare unequal");
}

/* ================================================================ the trace mode (G2 C-9) */
static uint32_t g_rng = 1u;
static uint32_t rnd(void)
{
    g_rng = g_rng * 1103515245u + 12345u;
    return (g_rng >> 8) & 0xFFFFFFu;
}

static void random_program(uint32_t seed, unsigned steps)
{
    static const uint16_t bits[] = { 0x0004u, 0x0008u, 0x0010u, 0x0020u, 0x0040u, 0x0080u, 0x2000u, 0x4000u };
    uint32_t a = SLED, pc0;
    unsigned i, k;

    g_rng = seed;
    (void)compose_with_mask_zero(&g_m);
    pc0 = g_m.cpu.pc;
    seed_word(&g_m, pc0, OP_JMP_ABSL);
    seed_word(&g_m, pc0 + 2u, (uint16_t)(SLED >> 16));
    seed_word(&g_m, pc0 + 4u, (uint16_t)SLED);
    for (i = 0u; i < 96u; i++) {
        uint32_t r = rnd() % 8u;
        uint16_t v = (uint16_t)(bits[rnd() % 8u] | bits[rnd() % 8u] | ((rnd() & 1u) ? 0x8000u : 0u));

        if (r <= 2u) {
            seed_word(&g_m, a, OP_NOP); a += 2u;
        } else if (r == 3u) {
            seed_word(&g_m, a, OP_EXG_D0_D1); a += 2u;
        } else if (r == 4u) {
            put_move_imm_abs(&g_m, a, (uint16_t)(v & 0xBFFFu), REG_INTREQ); a += 8u;
        } else if (r == 5u) {
            /* a SET carries INTEN; a CLR clears INTEN only one time in sixteen, so the program stays interruptible */
            uint16_t e = (v & 0x8000u) ? (uint16_t)(v | 0x4000u) : (uint16_t)((rnd() % 16u) ? (v & 0xBFFFu) : v);
            put_move_imm_abs(&g_m, a, e, REG_INTENA); a += 8u;
        } else if (r == 6u) {
            put_move_imm_abs(&g_m, a, (uint16_t)rnd(), REG_AUD0DAT); a += 8u;
        } else if (rnd() % 4u == 0u) {
            /* STOP, after enabling INTEN + COPER + SOFT so that the Copper's next write wakes it (Q2 a) */
            put_move_imm_abs(&g_m, a, 0xC014u, REG_INTENA); a += 8u;
            seed_word(&g_m, a, OP_STOP); seed_word(&g_m, a + 2u, 0x2000u); a += 4u;
        } else {
            seed_word(&g_m, a, OP_NOP); a += 2u;
        }
    }
    seed_word(&g_m, a, OP_BRA_W);
    seed_word(&g_m, a + 2u, (uint16_t)(SLED - (a + 2u)));
    /* a Copper list writing INTREQ and INTENA at pseudo-random beam positions, every frame */
    for (i = 0u; i < 16u; i++) {
        uint32_t l = LIST + 8u * i;
        uint16_t v = (uint16_t)(bits[rnd() % 8u] | ((rnd() % 4u) ? 0x8000u : 0u));   /* mostly SETs: a lively level */
        (void)am_memory_storage_write16(&g_m.memory, l + 0u,
                                        (uint16_t)((((20u + 14u * i) & 0xFFu) << 8) | ((rnd() % 0xE0u) & 0xFEu) | 1u));
        (void)am_memory_storage_write16(&g_m.memory, l + 2u, 0xFFFEu);
        (void)am_memory_storage_write16(&g_m.memory, l + 4u, (rnd() & 1u) ? 0x009Cu : 0x009Au);
        (void)am_memory_storage_write16(&g_m.memory, l + 6u, v);
    }
    (void)am_memory_storage_write16(&g_m.memory, LIST + 128u, 0xFFFFu);
    (void)am_memory_storage_write16(&g_m.memory, LIST + 130u, 0xFFFEu);
    (void)bus_write16(&g_m, REG_INTENA, 0xC07Cu);
    copper_arm(&g_m);
    for (k = 0u; k < steps; k++) {
        (void)step(&g_m);
    }
}

static int trace_mode(const char *name)
{
    g_quiet = 1;
    g_tracing = 1;
    if (strcmp(name, "T1") == 0) { t1_cpu_rise(); }
    else if (strcmp(name, "T2") == 0) { t2_cpu_fall(); }
    else if (strcmp(name, "T3") == 0) { t3_stop_wake(); }
    else if (strcmp(name, "T6") == 0) { t6_unit(); trace_line(&g_m); }
    else if (strcmp(name, "T8") == 0) { t8_merge(); trace_line(&g_m); }
    else if (strcmp(name, "T13") == 0) { t13_not_retired_by_clock(); }
    else if (strcmp(name, "RND1") == 0) { random_program(1u, 150000u); }
    else if (strcmp(name, "RND2") == 0) { random_program(2u, 150000u); }
    else if (strcmp(name, "RND3") == 0) { random_program(3u, 150000u); }
    else { fprintf(stderr, "unknown trace case %s\n", name); return 2; }
    printf("END checks=%d failures=%d\n", g_checks, g_failures);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "trace") == 0) {
        return trace_mode(argv[2]);
    }
    printf("test_ipl_write_latency (R0563, ADR-0023 Amendment A2, CC-41) - %s%s\n", TREE_NAME,
           HAVE_RULE ? "" : " [R0563_BASE_STUB: the unchanged rule]");
    t1_cpu_rise();
    t2_cpu_fall();
    t3_stop_wake();
    t4_event_not_masked();
    t5_enable_in_window();
    t6_unit();
    t7_reset();
    t8_merge();
    t9_same_bit();
    t10_copper_sweep();
    t11_auddat();
    t12_stale();
    t13_not_retired_by_clock();
    t14_invariant();
    teq();
    printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
