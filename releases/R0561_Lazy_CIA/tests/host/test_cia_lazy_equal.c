/*
 * R0561 - M15's TEST: am_chipset_state_equal compares the EXACT CIAs
 * (ADR-0022 Amendment A1 D5 O6 and D8 T3, RATIFIED by Francesco 2026-11-15),
 * stacked on R0559's exact audio counters (ADR-0041 A1 D5 O5). Under A1 two
 * chipsets in the same exact state may hold different representations (a
 * different payment history), and the comparison must see them EQUAL; two
 * whose exact CIA counters differ must compare UNEQUAL.
 *
 *   E1 (positive) two chipsets driven by the same program, except that one
 *      receives a value-neutral CIA write (TALO rewritten with the latch's own
 *      low byte while the timer runs: it pays and re-arms, O3) and the other
 *      does not; after three more colour clocks their exact state is the
 *      same: EQUAL. In the A1 build the case is shown non-vacuous: the CIA
 *      representations differ (debt or left).
 *   E2 (negative) two chipsets whose CIA-A Timer A was started from latches
 *      500 and 501 and whose TALO then holds the same value in both: every
 *      byte the same except the counter's exact value (by one): UNEQUAL.
 *   E3 two chipsets with identical histories compare EQUAL at every colour
 *      clock of a 5,000-clock run (both debts and horizons move in both).
 *   E4 (the stacked positive case) equal exact audio AND CIA state with
 *      different payment histories of BOTH: one chipset receives a
 *      value-neutral AUD0VOL write (pays the audio debt, R0559's O2) and a
 *      value-neutral CIA write, the other neither: EQUAL - which fails if any
 *      compared range includes aud_lazy_* or cia_lazy_*. In the A1 build both
 *      representations are shown to differ.
 *
 * Built against aminds_machine (A1) and, for the tests-first run, with
 * R0561_PRE_A1 against the unchanged machine (R0559's code: the CIAs are
 * compared by memcmp and E1-E4 hold for the same reason).
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef R0561_PRE_A1
#define R0561_LAZY 0
#define CIAW(m, which, reg, v) ((void)am_cia_write((which) == 0u ? &(m)->chipset.cia_a : &(m)->chipset.cia_b, (uint8_t)(reg), (uint8_t)(v)))
#else
#define R0561_LAZY 1
#define CIAW(m, which, reg, v) ((void)am_chipset_cia_write(&(m)->chipset, (which), (uint8_t)(reg), (uint8_t)(v)))
#endif

static int g_failures, g_checks;
#define CHECK(cond, ...) do { g_checks++; if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); g_failures++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static am_machine_t g_a, g_b;
static am_timing_t g_ta, g_tb;

static uint16_t exact_ta(const am_machine_t *m)
{
    am_cia_t e;
#if R0561_LAZY
    (void)am_chipset_cia_exact(&m->chipset, 0u, &e);
#else
    memcpy(&e, &m->chipset.cia_a, sizeof e);
#endif
    return e.ta.counter;
}

static int compose(am_machine_t *m, am_timing_t *t)
{
    unsigned i;
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK) { return 0; }
    if (am_timing_init(t, am_machine_profile_a500_pal.video_standard) != AM_OK) { return 0; }
    for (i = 0u; i < 0x400u; i += 2u) { (void)am_memory_storage_write16(&m->memory, 0x3000u + i, (uint16_t)(0x1111u * (i / 2u + 1u))); }
    return 1;
}
static void awr(am_machine_t *m, uint8_t reg, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, reg, v); }
static void tick(am_machine_t *m, am_timing_t *t) { (void)am_timing_tick(t); (void)am_chipset_tick(&m->chipset, t, &m->memory); }
static void both(unsigned n) { unsigned k; for (k = 0u; k < n; k++) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); } }
/* CIA-A Timer A from `latch`, continuous, disabled; CIA-B Timer B on E from 300, disabled; CIA-B Timer A latch 0, disabled (an underflow every tick) */
static void cias(am_machine_t *m, uint16_t latch)
{
    CIAW(m, 0u, AM_CIA_REG_TALO, latch & 0xFFu); CIAW(m, 0u, AM_CIA_REG_TAHI, latch >> 8); CIAW(m, 0u, AM_CIA_REG_CRA, 0x01u);
    CIAW(m, 1u, AM_CIA_REG_TBLO, 300u & 0xFFu); CIAW(m, 1u, AM_CIA_REG_TBHI, 300u >> 8); CIAW(m, 1u, AM_CIA_REG_CRB, 0x01u);
    CIAW(m, 1u, AM_CIA_REG_TALO, 0u); CIAW(m, 1u, AM_CIA_REG_TAHI, 0u); CIAW(m, 1u, AM_CIA_REG_CRA, 0x01u);
}
static void play0(am_machine_t *m, uint16_t per)
{
    awr(m, (uint8_t)AM_CHIPSET_CUSTOM_AUD0LCH, 0u);
    awr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 1u), 0x3000u);
    awr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u), 50u);
    awr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u), per);
    awr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u), 40u);
    awr(m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_AUD0));
}

int main(void)
{
    unsigned k;
    int all_equal = 1;

    printf("R0561 M15's test: am_chipset_state_equal compares the exact CIAs, stacked on the exact audio counters (%s)\n",
#ifdef R0561_PRE_A1
           "the unchanged machine, pre-A1"
#else
           "the machine, A1"
#endif
    );
    /* E1 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    cias(&g_a, 0x1234u); cias(&g_b, 0x1234u);
    both(2000u);
    CIAW(&g_a, 0u, AM_CIA_REG_TALO, 0x34u);        /* value-neutral: the latch's low byte is already $34, the timer runs (no load) */
    both(3u);
    CHECK(exact_ta(&g_a) == exact_ta(&g_b), "E1: the exact CIA-A counters are equal ($%04X, $%04X)", (unsigned)exact_ta(&g_a), (unsigned)exact_ta(&g_b));
#if R0561_LAZY
    CHECK(g_a.chipset.cia_lazy_debt != g_b.chipset.cia_lazy_debt || g_a.chipset.cia_lazy_left != g_b.chipset.cia_lazy_left,
          "E1 (non-vacuous): the CIA representations differ - debt %u/%u, left %u/%u",
          (unsigned)g_a.chipset.cia_lazy_debt, (unsigned)g_b.chipset.cia_lazy_debt, (unsigned)g_a.chipset.cia_lazy_left, (unsigned)g_b.chipset.cia_lazy_left);
#endif
    CHECK(am_chipset_state_equal(&g_a.chipset, &g_b.chipset) == 1, "E1 (positive): equal exact state with different payment histories compares EQUAL");

    /* E2 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    cias(&g_a, 500u); cias(&g_b, 501u);
    both(300u);
    CIAW(&g_a, 0u, AM_CIA_REG_TALO, 500u & 0xFFu); CIAW(&g_b, 0u, AM_CIA_REG_TALO, 500u & 0xFFu);   /* running: the latch changes, the counter does not */
    both(3u);
    CHECK((uint16_t)(exact_ta(&g_b) - exact_ta(&g_a)) == 1u && g_a.chipset.cia_a.ta.latch == g_b.chipset.cia_a.ta.latch,
          "E2: the exact CIA-A counters differ by one ($%04X, $%04X), the latches are equal ($%04X)",
          (unsigned)exact_ta(&g_a), (unsigned)exact_ta(&g_b), (unsigned)g_a.chipset.cia_a.ta.latch);
    CHECK(am_chipset_state_equal(&g_a.chipset, &g_b.chipset) == 0, "E2 (negative): differing exact counters compare UNEQUAL");

    /* E3 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    cias(&g_a, 700u); cias(&g_b, 700u);
    play0(&g_a, 700u); play0(&g_b, 700u);
    for (k = 0u; k < 5000u; k++) {
        tick(&g_a, &g_ta); tick(&g_b, &g_tb);
        if (am_chipset_state_equal(&g_a.chipset, &g_b.chipset) != 1) { all_equal = 0; }
    }
    CHECK(all_equal, "E3: identical histories compare EQUAL at every one of 5,000 colour clocks");

    /* E4 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    cias(&g_a, 0x1234u); cias(&g_b, 0x1234u);
    play0(&g_a, 3000u); play0(&g_b, 3000u);
    both(1000u);
    while (g_ta.hpos < 0x40u || g_ta.hpos > 0x60u) { both(1u); }                  /* outside the audio slot window */
    awr(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u), 40u);                    /* value-neutral: AUD0VOL already 40 */
    CIAW(&g_a, 0u, AM_CIA_REG_TALO, 0x34u);                                       /* value-neutral CIA write */
    both(3u);
    CHECK(exact_ta(&g_a) == exact_ta(&g_b) && am_chipset_aud_percnt(&g_a.chipset, 0u) == am_chipset_aud_percnt(&g_b.chipset, 0u),
          "E4: the exact CIA-A counters ($%04X, $%04X) and the exact audio counters (%u, %u) are equal",
          (unsigned)exact_ta(&g_a), (unsigned)exact_ta(&g_b), (unsigned)am_chipset_aud_percnt(&g_a.chipset, 0u), (unsigned)am_chipset_aud_percnt(&g_b.chipset, 0u));
    CHECK(g_a.chipset.aud_lazy_debt != g_b.chipset.aud_lazy_debt || g_a.chipset.aud_lazy_left != g_b.chipset.aud_lazy_left,
          "E4 (non-vacuous): the audio representations differ - debt %u/%u, left %u/%u",
          (unsigned)g_a.chipset.aud_lazy_debt, (unsigned)g_b.chipset.aud_lazy_debt, (unsigned)g_a.chipset.aud_lazy_left, (unsigned)g_b.chipset.aud_lazy_left);
#if R0561_LAZY
    CHECK(g_a.chipset.cia_lazy_debt != g_b.chipset.cia_lazy_debt || g_a.chipset.cia_lazy_left != g_b.chipset.cia_lazy_left,
          "E4 (non-vacuous): the CIA representations differ - debt %u/%u, left %u/%u",
          (unsigned)g_a.chipset.cia_lazy_debt, (unsigned)g_b.chipset.cia_lazy_debt, (unsigned)g_a.chipset.cia_lazy_left, (unsigned)g_b.chipset.cia_lazy_left);
#endif
    CHECK(am_chipset_state_equal(&g_a.chipset, &g_b.chipset) == 1, "E4 (the stacked positive case): equal exact audio and CIA state with different payment histories of both compares EQUAL");
    printf("R0561 M15's test: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
