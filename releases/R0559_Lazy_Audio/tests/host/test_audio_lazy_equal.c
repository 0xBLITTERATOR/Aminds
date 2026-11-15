/*
 * R0559 - M15's TEST: am_chipset_state_equal compares the EXACT audio
 * counters (ADR-0041 Amendment A1 D5 O5 and D8 T3, RATIFIED by Francesco
 * 2026-11-16). 23 files compare machines through am_chipset_state_equal; under
 * A1 two machines in the same exact state may hold different representations
 * (a different payment history), and two machines whose exact counters differ
 * may hold the same stored bytes. The comparison must see the first pair as
 * EQUAL and the second as UNEQUAL.
 *
 *   E1 (positive) two chipsets driven by the same program, except that one of
 *      them receives a value-neutral AUD0VOL write (it pays and clears the
 *      horizon, O2) and the other does not; after the next colour clocks
 *      their exact state is the same: they compare EQUAL. In the A1 build the
 *      case is shown non-vacuous: the two representations differ (debt, left
 *      or the stored counter).
 *   E2 (negative) two chipsets whose channel 0 was loaded from periods 500
 *      and 501 and whose AUD0PER then holds 500 in both: every byte the same
 *      except the counter's exact value (by one): they compare UNEQUAL.
 *   E3 two chipsets with identical histories compare EQUAL, at every colour
 *      clock of a 5,000-clock run (the debt and the horizon move in both).
 *
 * Built against aminds_machine (A1) and, for the tests-first run, with
 * R0559_PRE_A1 against the unchanged machine (where the comparison is a
 * memcmp and E1-E3 hold for the same reason).
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef R0559_PRE_A1
#define EXACT(m, c) ((m)->chipset.aud_percnt[(c)])
#define R0559_LAZY 0
#else
#define EXACT(m, c) am_chipset_aud_percnt(&(m)->chipset, (c))
#define R0559_LAZY 1
#endif

static int g_failures, g_checks;
#define CHECK(cond, ...) do { g_checks++; if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); g_failures++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static am_machine_t g_a, g_b;
static am_timing_t g_ta, g_tb;

static int compose(am_machine_t *m, am_timing_t *t)
{
    unsigned i;
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK) { return 0; }
    if (am_timing_init(t, am_machine_profile_a500_pal.video_standard) != AM_OK) { return 0; }
    for (i = 0u; i < 0x400u; i += 2u) { (void)am_memory_storage_write16(&m->memory, 0x3000u + i, (uint16_t)(0x1111u * (i / 2u + 1u))); }
    return 1;
}
static void wr(am_machine_t *m, uint8_t reg, uint16_t v) { (void)am_chipset_custom_write(&m->chipset, reg, v); }
static void tick(am_machine_t *m, am_timing_t *t) { (void)am_timing_tick(t); (void)am_chipset_tick(&m->chipset, t, &m->memory); }
static void play0(am_machine_t *m, uint16_t per)
{
    wr(m, (uint8_t)AM_CHIPSET_CUSTOM_AUD0LCH, 0u);
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 1u), 0x3000u);
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 2u), 50u);
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u), per);
    wr(m, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u), 40u);
    wr(m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_AUD0));
}

int main(void)
{
    unsigned k;
    int all_equal = 1;

    printf("R0559 M15's test: am_chipset_state_equal compares the exact audio counters (%s)\n",
#ifdef R0559_PRE_A1
           "the unchanged machine, pre-A1"
#else
           "the machine, A1"
#endif
    );
    /* E1 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    play0(&g_a, 3000u); play0(&g_b, 3000u);
    for (k = 0u; k < 1000u; k++) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); }
    while (g_ta.hpos < 0x40u || g_ta.hpos > 0x60u) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); }   /* outside the slot window */
    CHECK(g_a.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || g_a.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_LO,
          "E1: channel 0 is in an output state (%u), counter %u", (unsigned)g_a.chipset.aud_state[0], (unsigned)EXACT(&g_a, 0u));
    wr(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 4u), 40u);   /* value-neutral: AUD0VOL already 40 */
    for (k = 0u; k < 3u; k++) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); }
    CHECK(EXACT(&g_a, 0u) == EXACT(&g_b, 0u), "E1: the exact counters are equal (%u, %u)", (unsigned)EXACT(&g_a, 0u), (unsigned)EXACT(&g_b, 0u));
#if R0559_LAZY
    CHECK(g_a.chipset.aud_lazy_debt != g_b.chipset.aud_lazy_debt || g_a.chipset.aud_lazy_left != g_b.chipset.aud_lazy_left,
          "E1 (non-vacuous): the representations differ - debt %u/%u, left %u/%u",
          (unsigned)g_a.chipset.aud_lazy_debt, (unsigned)g_b.chipset.aud_lazy_debt,
          (unsigned)g_a.chipset.aud_lazy_left, (unsigned)g_b.chipset.aud_lazy_left);
#endif
    CHECK(am_chipset_state_equal(&g_a.chipset, &g_b.chipset) == 1,
          "E1 (positive): equal exact state with different payment histories compares EQUAL");

    /* E2 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    play0(&g_a, 500u); play0(&g_b, 501u);
    for (k = 0u; k < 300u; k++) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); }
    CHECK(g_a.chipset.aud_state[0] == g_b.chipset.aud_state[0]
          && (g_a.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_HI || g_a.chipset.aud_state[0] == (uint8_t)AM_CHIPSET_AUD_OUT_LO),
          "E2: both channels 0 in the same output state (%u, %u)", (unsigned)g_a.chipset.aud_state[0], (unsigned)g_b.chipset.aud_state[0]);
    wr(&g_a, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u), 500u); wr(&g_b, (uint8_t)(AM_CHIPSET_CUSTOM_AUD0LCH + 3u), 500u);
    for (k = 0u; k < 3u; k++) { tick(&g_a, &g_ta); tick(&g_b, &g_tb); }
    CHECK((uint16_t)(EXACT(&g_b, 0u) - EXACT(&g_a, 0u)) == 1u && g_a.chipset.aud_per[0] == g_b.chipset.aud_per[0],
          "E2: the exact counters differ by one (%u, %u), the periods are equal (%u)",
          (unsigned)EXACT(&g_a, 0u), (unsigned)EXACT(&g_b, 0u), (unsigned)g_a.chipset.aud_per[0]);
    CHECK(am_chipset_state_equal(&g_a.chipset, &g_b.chipset) == 0,
          "E2 (negative): differing exact counters compare UNEQUAL");

    /* E3 */
    if (!compose(&g_a, &g_ta) || !compose(&g_b, &g_tb)) { printf("  [FAIL] compose\n"); return 1; }
    play0(&g_a, 700u); play0(&g_b, 700u);
    for (k = 0u; k < 5000u; k++) {
        tick(&g_a, &g_ta); tick(&g_b, &g_tb);
        if (am_chipset_state_equal(&g_a.chipset, &g_b.chipset) != 1) { all_equal = 0; }
    }
    CHECK(all_equal, "E3: identical histories compare EQUAL at every one of 5,000 colour clocks");
    printf("R0559 M15's test: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
