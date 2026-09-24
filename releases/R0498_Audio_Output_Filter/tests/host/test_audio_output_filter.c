/*
 * R0498 - the audio output's low-pass filter (ADR-0045 Amendment A1,
 * RATIFIED by Francesco 2026-09-24).
 *
 * What this suite asserts, and nothing else:
 *
 *   1. reset leaves the network discharged and silence in gives silence
 *      out;
 *   2. the step response is the fixed-point arithmetic's own, value for
 *      value, and a step settles at EXACTLY the input (unity DC gain -
 *      the derivation in am_chipset.c, not a rounded coefficient set);
 *   3. an impulse decays to EXACTLY zero: no limit cycle, no DC offset;
 *   4. the switch (C-AU1): PA1 = 1 (LED dim) passes the input through
 *      unchanged, PA1 = 0 (bright) filters;
 *   5. the filter RUNS while bypassed - re-engaging mid-stream gives the
 *      value the network would hold, not a restart (the physical
 *      reading: the bypass routes around a network that stays charged);
 *   6. two machines driven identically are byte-identical, filter state
 *      included;
 *   7. a machine whose audio never plays leaves the state at zero.
 *
 * The expected values are the exact integer arithmetic's, computed from
 * the coefficients in am_chipset.c by the same recurrence and written
 * here as literals: a test that recomputed them with the implementation's
 * own expression would assert nothing.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_cia.h"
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

static am_machine_t g_a;
static am_machine_t g_b;

static am_status_t compose(am_machine_t *m)
{
    memset(m, 0, sizeof(*m));
    return am_machine_init(m);
}

/* C-AU1's two states, driven the Amiga's own way: CIA-A PRA bit 1 is an
 * OUTPUT (DDRA bit 1 = 1, which Kickstart sets), so writing PRA drives
 * the pin. */
static void set_led(am_machine_t *m, int pa1)
{
    (void)am_cia_write(&m->chipset.cia_a, AM_CIA_REG_DDRA, 0x03u);
    (void)am_cia_write(&m->chipset.cia_a, AM_CIA_REG_PRA,
                       (uint8_t)(pa1 ? 0x02u : 0x00u));
}

static int16_t step_once(am_machine_t *m, int16_t l, int16_t r, int16_t *out_r)
{
    int16_t fl = 0;
    int16_t fr = 0;

    if (am_chipset_audio_filter(&m->chipset, l, r, &fl, &fr) != AM_OK) {
        return -1;
    }
    if (out_r != NULL) {
        *out_r = fr;
    }
    return fl;
}

int main(void)
{
    /* The exact integer step response of the shipped coefficients to a
     * +16,384 step, taps 1..8, and the settled value. */
    static const int16_t k_step[8] = { 14, 124, 552, 1615, 3548, 6323, 9613, 12908 };
    /* and the impulse response's first eight. */
    static const int16_t k_impulse[8] = { 14, 110, 428, 1063, 1933, 2774, 3290, 3296 };
    unsigned i;
    int16_t y = 0;
    int16_t yr = 0;
    int ok;

    printf("test_audio_output_filter (R0498, ADR-0045 A1)\n");

    /* ---- 1. reset: discharged, and silence in -> silence out */
    CHECK(compose(&g_a) == AM_OK, "a machine composes");
    set_led(&g_a, 0);
    ok = 1;
    for (i = 0u; i < 64u; i++) {
        if (step_once(&g_a, 0, 0, &yr) != 0 || yr != 0) { ok = 0; }
    }
    CHECK(ok, "*** 1. a reset machine's network is discharged: 64 taps of silence "
              "in, silence out, on both sides");

    /* ---- 2. the step response, value for value, settling at unity */
    CHECK(compose(&g_a) == AM_OK, "a machine composes");
    set_led(&g_a, 0);
    ok = 1;
    for (i = 0u; i < 8u; i++) {
        y = step_once(&g_a, 16384, 16384, &yr);
        if (y != k_step[i] || yr != k_step[i]) { ok = 0; }
    }
    CHECK(ok, "*** 2. the step response's first eight taps are the fixed-point "
              "arithmetic's own values (14, 124, 552, 1615, 3548, 6323, 9613, 12908) "
              "on both sides");
    for (i = 8u; i < 200u; i++) {
        y = step_once(&g_a, 16384, 16384, &yr);
    }
    CHECK(y == 16384 && yr == 16384,
          "...and a step settles at EXACTLY the input - unity DC gain by "
          "construction (the numerators are derived from the rounded "
          "denominators, am_chipset.c); an independently rounded set settles at "
          "16,398, a 14-LSB error with no source");

    /* ---- 3. the impulse decays to exactly zero */
    CHECK(compose(&g_a) == AM_OK, "a machine composes");
    set_led(&g_a, 0);
    ok = 1;
    y = step_once(&g_a, 16384, 16384, &yr);
    if (y != k_impulse[0]) { ok = 0; }
    for (i = 1u; i < 8u; i++) {
        y = step_once(&g_a, 0, 0, &yr);
        if (y != k_impulse[i]) { ok = 0; }
    }
    CHECK(ok, "*** 3. the impulse response's first eight taps are exact");
    ok = 1;
    for (i = 8u; i < 400u; i++) {
        y = step_once(&g_a, 0, 0, &yr);
        if (i >= 120u && (y != 0 || yr != 0)) { ok = 0; }
    }
    CHECK(ok, "...and it decays to EXACTLY zero and stays there - no limit cycle, "
              "no DC offset, which a fixed-point IIR only gets by construction");

    /* ---- 4. the switch, both ways (C-AU1) */
    CHECK(compose(&g_a) == AM_OK, "a machine composes");
    set_led(&g_a, 1);                       /* LED dim: bypass */
    ok = 1;
    for (i = 0u; i < 32u; i++) {
        int16_t in = (int16_t)((i & 1u) ? 12000 : -12000);
        y = step_once(&g_a, in, in, &yr);
        if (y != in || yr != in) { ok = 0; }
    }
    CHECK(ok, "*** 4. PA1 = 1 (LED dim) BYPASSES: a 24,000-peak square wave comes "
              "out sample for sample, which is what the model did before A1 and "
              "what node00EE's \"bypass the low pass filter\" says");
    set_led(&g_a, 0);
    y = step_once(&g_a, 12000, 12000, &yr);
    CHECK(y != 12000,
          "...and PA1 = 0 (bright) filters: the same input no longer passes through");

    /* ---- 5. the network stays charged while bypassed */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    set_led(&g_a, 0);
    set_led(&g_b, 0);
    for (i = 0u; i < 40u; i++) {            /* both charge on the same signal */
        (void)step_once(&g_a, 16384, 16384, NULL);
        (void)step_once(&g_b, 16384, 16384, NULL);
    }
    set_led(&g_b, 1);                       /* B bypasses for a while... */
    for (i = 0u; i < 40u; i++) {
        (void)step_once(&g_a, -16384, -16384, NULL);
        (void)step_once(&g_b, -16384, -16384, NULL);
    }
    set_led(&g_b, 0);                       /* ...and comes back */
    y = step_once(&g_a, -16384, -16384, NULL);
    yr = step_once(&g_b, -16384, -16384, NULL);
    CHECK(y == yr,
          "*** 5. a machine that bypassed for 40 taps and re-engaged emits exactly "
          "what a machine that never bypassed emits: the network ran the whole "
          "time, so the switch itself makes no step (A1.D3's physical reading)");
    CHECK(memcmp(&g_a.chipset.aud_flt_bq, &g_b.chipset.aud_flt_bq,
                 sizeof g_a.chipset.aud_flt_bq) == 0
              && memcmp(&g_a.chipset.aud_flt_op, &g_b.chipset.aud_flt_op,
                        sizeof g_a.chipset.aud_flt_op) == 0,
          "...and their filter state is byte-identical");

    /* ---- 6. determinism across instances */
    CHECK(compose(&g_a) == AM_OK && compose(&g_b) == AM_OK, "two machines compose");
    set_led(&g_a, 0);
    set_led(&g_b, 0);
    for (i = 0u; i < 500u; i++) {
        int16_t in = (int16_t)(((int)(i * 2731u) % 32768) - 16384);
        (void)step_once(&g_a, in, (int16_t)(-in), NULL);
        (void)step_once(&g_b, in, (int16_t)(-in), NULL);
    }
    CHECK(memcmp(&g_a.chipset, &g_b.chipset, sizeof g_a.chipset) == 0,
          "*** 6. 500 taps of a pseudo-random signal leave the two chipsets "
          "byte-identical - the filter's state is am_chipset_t's, so the existing "
          "cross-instance determinism suites cover it (A1.D4)");

    /* ---- 7. a machine that never plays keeps the network at zero */
    CHECK(compose(&g_a) == AM_OK, "a machine composes");
    set_led(&g_a, 0);
    for (i = 0u; i < 256u; i++) {
        (void)step_once(&g_a, 0, 0, NULL);
    }
    ok = 1;
    {
        const unsigned char *p = (const unsigned char *)&g_a.chipset.aud_flt_bq;
        size_t n = sizeof g_a.chipset.aud_flt_bq + sizeof g_a.chipset.aud_flt_op;
        size_t j;

        for (j = 0u; j < n; j++) {
            if (p[j] != 0u) { ok = 0; }
        }
    }
    CHECK(ok, "*** 7. a machine whose audio never plays leaves every byte of the "
              "filter's state at zero - the output stage adds no drift to a silent "
              "machine");

    if (g_failures != 0) {
        printf("%d AUDIO OUTPUT FILTER CHECK(S) FAILED\n", g_failures);
        return 1;
    }
    printf("ALL AUDIO OUTPUT FILTER CHECKS PASSED\n");
    return 0;
}
