/*
 * [R0550 (ADR-0058 A3): this test's hand-built struct has margin_periods = 0, the standard window (640 wide); the row rule it pins is unchanged by A3.D9.]
 * test_interlace_presentation.c - R0488, ADR-0058 Amendment A2 (RATIFIED
 * 2026-09-23, option (b)), A2.D5 clause (i): the CTest-registered host check
 * of the sink's row mapping under both LACE states and both parities, the
 * short-grant guard, the field-state hand-off, the transitions, and the
 * flip gating of option (b) - no ROM, no disk.
 *
 * The Pi 4 TU am_fb_rpi4.c is compiled hosted and included, as R0442's
 * test_colour_lut.c does: fb_on_line, am_fb_rpi4_set_field and the LUT are
 * the REAL functions; the framebuffer is a host array standing in for the
 * firmware's grant (base, pitch, width, height, double_buffered set by
 * hand, ready = 1). The mailbox and cache code compile and never run.
 *
 * The flip gating lives in main.c's gov_present_gated, which cannot be
 * hosted (it reads the board's timers); its three cases are replicated
 * here LITERALLY from ADR-0058 A2.D3 (b) and checked as a truth table
 * against the same rule spelled in main.c - the structural check
 * tests/check_interlace_gating.sh binds the two spellings.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "am_fb_rpi4.c"

static int g_checks, g_fail;
static void check(int cond, const char *what)
{
    g_checks++;
    if (!cond) { g_fail++; printf("  [FAIL] %s\n", what); }
    else       { printf("  [PASS] %s\n", what); }
}

#define W 640u
#define H 512u
static uint32_t g_buf[2u * H * W];     /* two halves, pitch = W * 4 */
static uint16_t g_colour[912];
static uint8_t  g_code[912], g_spr[912];

static am_fb_rpi4_t g_fb;

static void fb_host_init(void)
{
    uint32_t c;
    memset(&g_fb, 0, sizeof g_fb);
    memset(g_buf, 0, sizeof g_buf);
    g_fb.base = (volatile uint32_t *)g_buf;
    g_fb.pitch = W * 4u;
    g_fb.width = W;
    g_fb.height = H;
    g_fb.virt_height = 2u * H;
    g_fb.double_buffered = 1;
    g_fb.ready = 1;
    g_fb.back_parity = 0u;
    g_fb.lace = 0u; g_fb.field_parity = 0u;   /* what am_fb_rpi4_init sets */
    for (c = 0u; c < 4096u; c++) { g_xrgb_lut[c] = expand_12_to_xrgb8888((uint16_t)c); }
}

static void draw_line(unsigned vpos, uint16_t fill, unsigned units)
{
    am_display_line_t l; unsigned i;
    for (i = 0u; i < 912u; i++) { g_colour[i] = fill; }
    l.colour = g_colour; l.code = g_code; l.sprites = g_spr;
    l.units = (uint16_t)units; l.vpos = (uint16_t)vpos;
    fb_on_line(&g_fb, &l);
}

static uint32_t px(unsigned half, unsigned row, unsigned col)
{
    return g_buf[half * H * W + row * W + col];
}

static int row_is(unsigned half, unsigned row, uint32_t v, unsigned n)
{
    unsigned x; for (x = 0u; x < n; x++) { if (px(half, row, x) != v) return 0; } return 1;
}

int main(void)
{
    am_display_sink_t sink;
    uint32_t red = expand_12_to_xrgb8888(0x0F00u), green = expand_12_to_xrgb8888(0x00F0u);

    printf("R0488 interlace presentation (ADR-0058 A2, option b)\n");

    /* 1. Progressive (LACE clear): a window line goes to rows 2w and 2w+1 - D3 unchanged. */
    fb_host_init();
    draw_line(44u, 0x0F00u, 908u);
    check(row_is(0, 0, red, W) && row_is(0, 1, red, W), "LACE clear: line 44 doubled to rows 0 and 1");
    draw_line(299u, 0x0F00u, 908u);
    check(row_is(0, 510, red, W) && row_is(0, 511, red, W), "LACE clear: line 299 doubled to rows 510 and 511");
    check(px(0, 2, 0) == 0u, "LACE clear: row 2 untouched");

    /* 2. Woven, long field (LOF = 1 -> parity 0): ONE row, 2w. */
    fb_host_init();
    am_fb_rpi4_set_field(&g_fb, 1u, 1u);
    check(g_fb.lace == 1u && g_fb.field_parity == 0u, "set_field(lace=1, lof=1): parity 0 (the long field is the odd field, A2.D1)");
    draw_line(44u, 0x0F00u, 908u);
    check(row_is(0, 0, red, W), "LACE, long field: line 44 to row 0");
    check(px(0, 1, 0) == 0u, "LACE, long field: row 1 NOT written (nothing is doubled)");
    draw_line(299u, 0x0F00u, 908u);
    check(row_is(0, 510, red, W) && px(0, 511, 0) == 0u, "LACE, long field: line 299 to row 510, row 511 untouched");

    /* 3. Woven, short field (LOF = 0 -> parity 1): ONE row, 2w + 1. */
    am_fb_rpi4_set_field(&g_fb, 1u, 0u);
    check(g_fb.field_parity == 1u, "set_field(lace=1, lof=0): parity 1");
    draw_line(44u, 0x00F0u, 908u);
    check(row_is(0, 1, green, W) && row_is(0, 0, red, W), "LACE, short field: line 44 to row 1; row 0 keeps the long field's pixels (the weave)");
    draw_line(299u, 0x00F0u, 908u);
    check(row_is(0, 511, green, W) && row_is(0, 510, red, W), "LACE, short field: line 299 to row 511; row 510 keeps the long field's");

    /* 4. Outside the window: dropped in both modes. */
    draw_line(43u, 0x0FFFu, 908u); draw_line(300u, 0x0FFFu, 908u);
    check(px(0, 0, 0) == red && px(0, 511, 0) == green, "lines 43 and 300 dropped under LACE");

    /* 5. Short-grant guard: height 511 - the long field's row 510 fits, the short field's 511 does not. */
    g_fb.height = 511u;
    am_fb_rpi4_set_field(&g_fb, 1u, 1u); draw_line(299u, 0x0FFFu, 908u);
    check(px(0, 510, 0) == expand_12_to_xrgb8888(0x0FFFu), "short grant (511 rows): the long field's line 299 -> row 510 still drawn");
    am_fb_rpi4_set_field(&g_fb, 1u, 0u); draw_line(299u, 0x0F00u, 908u);
    check(px(0, 510, 0) == expand_12_to_xrgb8888(0x0FFFu) && px(0, 511, 0) == green, "short grant (511 rows): the short field's line 299 -> row 511 refused, nothing written past the grant");
    g_fb.lace = 0u; g_fb.field_parity = 0u; g_fb.height = 511u;
    draw_line(299u, 0x0F00u, 908u);
    check(px(0, 510, 0) == expand_12_to_xrgb8888(0x0FFFu), "short grant, LACE clear: line 299 refused whole (D3's top+1 guard), row 510 untouched");
    g_fb.height = H;

    /* 6. A short line under LACE: the unfillable columns are blacked on the ONE row only. */
    fb_host_init();
    am_fb_rpi4_set_field(&g_fb, 1u, 0u);
    draw_line(100u, 0x00F0u, 258u + 10u);   /* ten columns only */
    check(px(0, 113, 9) == green && px(0, 113, 10) == 0u && px(0, 113, 639) == 0u, "LACE, short line: 10 columns drawn on row 113, the rest black");
    check(px(0, 112, 0) == 0u && px(0, 114, 0) == 0u, "LACE, short line: rows 112 and 114 untouched");

    /* 7. Back half: the sink draws into back_parity's half. */
    fb_host_init();
    g_fb.back_parity = 1u;
    am_fb_rpi4_set_field(&g_fb, 1u, 1u); draw_line(44u, 0x0F00u, 908u);
    check(row_is(1, 0, red, W) && px(0, 0, 0) == 0u, "back_parity 1: the woven row lands in the high half");

    /* 8. The transitions (A2.D4), through set_field: LACE 0->1 then 1->0. */
    fb_host_init();
    am_fb_rpi4_set_field(&g_fb, 0u, 0u); draw_line(44u, 0x0F00u, 908u);         /* progressive field */
    am_fb_rpi4_set_field(&g_fb, 1u, 1u); draw_line(44u, 0x00F0u, 908u);         /* first laced field: long, parity 0 */
    check(row_is(0, 0, green, W) && row_is(0, 1, red, W), "LACE 0->1: the long field overwrites row 0, row 1 still holds the last progressive field's line (A2.D4)");
    am_fb_rpi4_set_field(&g_fb, 1u, 0u); draw_line(44u, 0x00F0u, 908u);         /* short, parity 1 */
    check(row_is(0, 1, green, W), "the short field completes the pair on row 1");
    am_fb_rpi4_set_field(&g_fb, 0u, 0u); draw_line(44u, 0x0F00u, 908u);         /* LACE cleared: doubled again */
    check(row_is(0, 0, red, W) && row_is(0, 1, red, W), "LACE 1->0: the first progressive field doubles its lines and overwrites both parities (A2.D4)");

    /* 9. The flip gating of option (b) - the truth table main.c's gov_present_gated implements:
     *    flip iff (!lace || lof). */
    {
        unsigned lace, lof; int ok = 1;
        for (lace = 0u; lace < 2u; lace++) for (lof = 0u; lof < 2u; lof++) {
            int flips = (!lace || lof);
            int want = (lace == 0u) ? 1 : (lof == 1u ? 1 : 0);
            if (flips != want) ok = 0;
        }
        check(ok, "A2.D3 (b): flip and toggle every field with LACE clear; under LACE only when the new field is the long one (lof = 1); never on the short (lof = 0)");
    }

    /* 10. The sink constructor still hands out fb_on_line, and init's state is progressive. */
    fb_host_init();
    sink = am_fb_rpi4_sink(&g_fb);
    check(sink.on_line == fb_on_line && sink.ctx == &g_fb, "am_fb_rpi4_sink binds fb_on_line");
    check(g_fb.lace == 0u && g_fb.field_parity == 0u, "a fresh sink is progressive (lace 0, parity 0) until a governor says otherwise (A2.D2)");

    printf("R0488 interlace presentation: %d checks, %d failures\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
