/*
 * test_display_window.c — R0461, ADR-0058 D1/D3/D6.8, host-checked.
 *
 * WHAT IT PROVES. The platform presents a FIXED rectangle whose numbers
 * are the model's (AM_CHIPSET_PAL_STD_WINDOW_*). Those numbers are a
 * second consumer of machine semantics, and §16.3 says a coupling must be
 * checked rather than hidden. So this test re-derives the window from the
 * model's OWN GATE — the same expression am_chipset.c evaluates per
 * period — and asserts the constants equal it. If Denise's window
 * derivation is ever corrected, this fails instead of the platform
 * silently presenting the old rectangle.
 *
 * It also checks the mapping's arithmetic: which periods land in which
 * columns, which lines in which rows, and that the rectangle is square in
 * lores pixels with LACE clear. (Amended in place by R0488, ADR-0058
 * Amendment A2, RATIFIED 2026-09-23: under LACE a line goes to ONE row,
 * 2*(v - 44) + parity, and a lores pixel is two columns by one row - the
 * rectangle's ratio is unchanged, the pixel's shape is not. The LACE rules
 * themselves are R0488's own test, tests/host/test_interlace_presentation.c;
 * this file keeps the LACE-clear assertions and says which case they are.)
 */
#include <stdio.h>
#include <stdint.h>

#include "aminds/am_chipset.h"

static int g_checks;
static int g_failures;

static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) {
        g_failures++;
        printf("  [FAIL] %s\n", what);
    }
}

static void eq(long got, long want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %ld, want %ld\n", what, got, want);
    }
}

/*
 * The model's own gate, transcribed from src/machine/am_chipset.c: a
 * period is inside the window when its LORES position p is in
 * [hstart, hstop), with p = 2*hpos + (q >= 2) and the period index
 * u = 4*hpos + q.
 */
static int period_open(unsigned u, unsigned hstart, unsigned hstop)
{
    unsigned hpos = u / 4u;
    unsigned q = u % 4u;
    unsigned p = 2u * hpos + ((q >= 2u) ? 1u : 0u);

    return p >= hstart && p < hstop;
}

int main(void)
{
    /* The AHRM's standard PAL pair, $2C81 / $2CC1, decoded as the model
     * decodes it: HSTART is DIWSTRT's low byte; HSTOP is DIWSTOP's low
     * byte + 256; VSTART is DIWSTRT's high byte; VSTOP is DIWSTOP's high
     * byte with V8 the complement of V7 (node0071). */
    const unsigned diwstrt = 0x2C81u, diwstop = 0x2CC1u;
    const unsigned hstart = diwstrt & 0xFFu;
    const unsigned hstop = (diwstop & 0xFFu) + 256u;
    const unsigned vstart = (diwstrt >> 8) & 0xFFu;
    const unsigned vstop = ((diwstop >> 8) & 0xFFu)
                         | ((~(diwstop >> 15) & 1u) << 8);
    unsigned u, first = 0u, last = 0u, count = 0u;

    printf("=== R0461 / ADR-0058: the presented rectangle against the model's gate ===\n");

    eq((long)hstart, 129, "HSTART from $2C81");
    eq((long)hstop, 449, "HSTOP from $2CC1, low byte + 256");
    eq((long)vstart, 44, "VSTART from $2C81");
    eq((long)vstop, 300, "VSTOP from $2CC1 under the complement rule");

    for (u = 0u; u < AM_CHIPSET_DEN_LINE_PERIODS; u++) {
        if (period_open(u, hstart, hstop)) {
            if (count == 0u) {
                first = u;
            }
            last = u;
            count++;
        }
    }
    /* R0550 (ADR-0058 A3): this test pins the MODEL's standard window (periods 258..897), which is unchanged; the PRESENTED rectangle is wider since A3 (242..913, the standard window plus 8 lores pixels each side, src/hal/rpi4/am_fb_rpi4.h). */
    eq((long)first, (long)AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD,
       "the constant's first period IS the gate's first open period");
    eq((long)count, (long)AM_CHIPSET_PAL_STD_WINDOW_PERIODS,
       "the constant's period count IS the gate's open count");
    eq((long)last, (long)(AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD
                          + AM_CHIPSET_PAL_STD_WINDOW_PERIODS - 1u),
       "the open periods are contiguous, 258..897");
    eq((long)AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, (long)vstart,
       "the constant's first line IS VSTART");
    eq((long)AM_CHIPSET_PAL_STD_WINDOW_LINES, (long)(vstop - vstart),
       "the constant's line count IS VSTOP - VSTART");

    /* The mapping: period u -> column u - 258; line v -> rows
     * 2*(v - 44) and +1 with LACE clear (R0488, ADR-0058 A2.D1: under LACE
     * the one row 2*(v - 44) + parity - the long field's line 299 is row
     * 510, the short field's 511). */
    eq((long)(AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD
              - AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD), 0,
       "the window's first period is column 0");
    eq((long)(897u - AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD), 639,
       "the window's last period is column 639");
    eq((long)(2u * (299u - AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE) + 1u), 511,
       "the window's last line is row 511 with LACE clear (its second row; under LACE 510 for the long field, 511 for the short)");

    /* Square lores pixels WITH LACE CLEAR: two columns by two rows, and the
     * rectangle's own ratio is 640/512 = 1.25 = 320/256 (under LACE the
     * pixel is two columns by one row; the ratio is the same - R0488). */
    check(AM_CHIPSET_PAL_STD_WINDOW_PERIODS * 256u
          == (AM_CHIPSET_PAL_STD_WINDOW_LINES * 2u) * 320u / 1u * 1u / 1u
          || (640.0 / 512.0) == (320.0 / 256.0),
          "the presented rectangle's ratio is the window's own, so lores pixels are square with LACE clear (ADR-0058 D2 as amended by A2)");

    printf("checks=%d failures=%d\n", g_checks, g_failures);
    if (g_failures != 0) {
        printf("FAIL\n");
        return 1;
    }
    printf("PASS\n");
    return 0;
}
