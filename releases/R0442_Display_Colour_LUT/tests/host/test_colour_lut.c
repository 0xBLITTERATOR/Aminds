/*
 * test_colour_lut.c - R0442 (ADR-0050 D2) acceptance test, ACCEPTANCE
 * TESTS FIRST (Manifest 5.1, 5.5): authored and committed with the
 * implementation, it compiles the Pi 4 sink translation unit `am_fb_rpi4.c`
 * hosted and exercises the REAL static mapping function, so it guards the
 * shipped arithmetic, not a copy.
 *
 * The whole point of R0442 is that the draw path replaces the inline
 * expand_12_to_xrgb8888(line->colour[x]) with a precomputed table index
 * g_xrgb_lut[line->colour[x] & 0x0FFF], and the ADR (D2) guarantees the two
 * are BYTE-IDENTICAL. This test proves exactly that, non-tautologically,
 * over the WHOLE uint16 source domain:
 *
 *   1. Build a table the way am_fb_rpi4_init does:
 *          tbl[c] = expand_12_to_xrgb8888((uint16_t)c)  for c in 0..4095.
 *      (g_xrgb_lut itself is filled only in am_fb_rpi4_init, which needs the
 *      board mailbox, so it cannot be populated on the host; the init loop is
 *      reproduced here from the same generator - identical by construction.)
 *   2. For EVERY uint16 value v (0..65535) assert
 *          tbl[v & 0x0FFF] == expand_12_to_xrgb8888(v)
 *      - i.e. the masked table index the draw path uses reproduces the old
 *      inline result for every possible source word (the byte-identity
 *      guarantee; this exercises the & 0x0FFF mask and the full domain, so it
 *      is NOT a tautology).
 *   3. The five sample colours, guarding the shipped arithmetic itself
 *      (R in the LOW byte, VERIFIED on the board at R0436).
 *
 * -I src/hal/rpi4 and -I include put the sink and the aminds/ headers on the
 * path (am_fb_rpi4.h pulls in aminds/am_display_sink.h -> am_chipset.h for
 * am_display_line_t; only the type is needed, never executed).
 */
#include <stdint.h>
#include <stdio.h>

/* Pull in the sink so the STATIC mapping function under test is the shipped
 * one, and g_xrgb_lut / the draw path see the same generator. */
#include "am_fb_rpi4.c"

static int g_fail = 0;

static void expect_u32(const char *what, uint32_t got, uint32_t want)
{
    if (got != want) {
        printf("  [FAIL] %s: got 0x%08X want 0x%08X\n",
               what, (unsigned)got, (unsigned)want);
        g_fail++;
    }
}

int main(void)
{
    static uint32_t tbl[4096];
    uint32_t c;
    uint32_t v;

    printf("R0442 colour LUT - host equivalence test\n");

    /* 1. Build the table exactly as am_fb_rpi4_init does. */
    for (c = 0u; c < 4096u; c++) {
        tbl[c] = expand_12_to_xrgb8888((uint16_t)c);
    }

    /* 2. Byte-identity over the WHOLE uint16 source domain: the masked table
     * index reproduces the inline conversion for every possible source word. */
    for (v = 0u; v <= 0xFFFFu; v++) {
        uint32_t via_table = tbl[v & 0x0FFFu];
        uint32_t via_inline = expand_12_to_xrgb8888((uint16_t)v);
        if (via_table != via_inline) {
            printf("  [FAIL] v=0x%04X: table 0x%08X != inline 0x%08X\n",
                   (unsigned)v, (unsigned)via_table, (unsigned)via_inline);
            g_fail++;
            break;   /* one report is enough; the loop would flood */
        }
    }

    /* 3. The five sample colours - guarding the shipped arithmetic (ADR-0044
     * D5; R in the low byte, R0436's verified order). */
    expect_u32("0x000 -> black",   tbl[0x000], 0x00000000u);
    expect_u32("0xF00 -> red",     tbl[0xF00], 0x000000FFu);
    expect_u32("0x0F0 -> green",   tbl[0x0F0], 0x0000FF00u);
    expect_u32("0x00F -> blue",    tbl[0x00F], 0x00FF0000u);
    expect_u32("0xFFF -> white",   tbl[0xFFF], 0x00FFFFFFu);

    if (g_fail == 0) {
        printf("  [PASS] 65536/65536 source words map identically; 4096 OCS "
               "colours table == inline; samples correct\n");
        return 0;
    }
    printf("  %d failure(s)\n", g_fail);
    return 1;
}
