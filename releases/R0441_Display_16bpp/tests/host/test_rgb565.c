/*
 * test_rgb565.c - R0441 (ADR-0049 D1/D3) acceptance test, ACCEPTANCE
 * TESTS FIRST (Manifest 5.1, 5.5): it is authored and committed BEFORE
 * the implementation, and it will not compile until
 * `expand_12_to_rgb565` exists in the sink - which is the point.
 *
 * It compiles the Pi 4 sink translation unit `am_fb_rpi4.c` freestanding
 * (the same posture tools/check_rpi4_driver_syntax.sh uses for the other
 * board files) and exercises the REAL static mapping function, so a
 * change to the shipped arithmetic is what these assertions guard - not
 * a copy of it. The board's own byte/bit order (RGB565 vs BGR565) is a
 * bring-up VERIFY (D2 item 3, compile-time AM_FB_RPI4_RGB565_SWAP); this
 * test is built with the DEFAULT (no swap) packing and asserts that.
 *
 * The mapping is pure arithmetic (R0440's precedent for host-testing a
 * format), so host execution is conclusive for the MODEL side; the
 * in-memory order and the granted depth remain the board's (D2).
 *
 * What is asserted (spec 3):
 *   1. the four/five sample colours;
 *   2. each channel's expansion (r5, g6, b5) is INJECTIVE over its 16
 *      inputs (16 distinct outputs), and hits 0 and its per-channel max;
 *   3. the composite is INJECTIVE over ALL 4096 OCS colours (lossless);
 *   4. the depth-32 XRGB8888 path is UNCHANGED (R in the low byte) -
 *      guarding the fallback (C-1).
 */
#include <stdint.h>
#include <stdio.h>

/* Pull in the sink so the STATIC mapping functions are the ones tested.
 * -I src/hal/rpi4 puts this header/source pair on the include path. */
#include "am_fb_rpi4.c"

#if defined(AM_FB_RPI4_RGB565_SWAP)
#error "test_rgb565.c asserts the DEFAULT RGB565 packing; build it without AM_FB_RPI4_RGB565_SWAP"
#endif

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
    /* --- 1. the sample colours (spec 3) --- */
    expect_u32("rgb565(0x000)", expand_12_to_rgb565(0x000u), 0x0000u);
    expect_u32("rgb565(0xF00)", expand_12_to_rgb565(0xF00u), 0xF800u);
    expect_u32("rgb565(0x0F0)", expand_12_to_rgb565(0x0F0u), 0x07E0u);
    expect_u32("rgb565(0x00F)", expand_12_to_rgb565(0x00Fu), 0x001Fu);
    expect_u32("rgb565(0xFFF)", expand_12_to_rgb565(0xFFFu), 0xFFFFu);

    /* --- 2. per-channel injectivity over the 16 inputs (spec 3) ---
     * Extract each channel from the packed default-RGB565 word:
     * R in bits 15:11, G in 10:5, B in 4:0. A channel is injective iff
     * its 16 outputs are all distinct. */
    {
        int i, j;
        uint32_t r5[16], g6[16], b5[16];
        for (i = 0; i < 16; i++) {
            r5[i] = (expand_12_to_rgb565((uint16_t)((unsigned)i << 8)) >> 11) & 0x1Fu;
            g6[i] = (expand_12_to_rgb565((uint16_t)((unsigned)i << 4)) >> 5) & 0x3Fu;
            b5[i] = (expand_12_to_rgb565((uint16_t)(unsigned)i) & 0x1Fu);
        }
        /* endpoints: 0x0 -> 0, 0xF -> per-channel max */
        expect_u32("r5(0)",  r5[0],  0u);
        expect_u32("r5(15)", r5[15], 31u);
        expect_u32("g6(0)",  g6[0],  0u);
        expect_u32("g6(15)", g6[15], 63u);
        expect_u32("b5(0)",  b5[0],  0u);
        expect_u32("b5(15)", b5[15], 31u);
        /* injectivity: no two inputs share an output */
        for (i = 0; i < 16; i++) {
            for (j = i + 1; j < 16; j++) {
                if (r5[i] == r5[j]) { printf("  [FAIL] r5 collision %d,%d\n", i, j); g_fail++; }
                if (g6[i] == g6[j]) { printf("  [FAIL] g6 collision %d,%d\n", i, j); g_fail++; }
                if (b5[i] == b5[j]) { printf("  [FAIL] b5 collision %d,%d\n", i, j); g_fail++; }
            }
        }
    }

    /* --- 3. composite injectivity over ALL 4096 OCS colours (spec 3) ---
     * 4096 distinct inputs must map to 4096 distinct RGB565 words: the
     * "lossless for OCS" claim (F-16-2), checked exhaustively, not sampled. */
    {
        static uint8_t seen[65536];
        unsigned c;
        unsigned distinct = 0u;
        for (c = 0u; c < 65536u; c++) { seen[c] = 0u; }
        for (c = 0u; c < 4096u; c++) {
            uint16_t p = expand_12_to_rgb565((uint16_t)c);
            if (seen[p]) {
                printf("  [FAIL] composite collision at OCS 0x%03X -> 0x%04X\n",
                       c, (unsigned)p);
                g_fail++;
            } else {
                seen[p] = 1u;
                distinct++;
            }
        }
        if (distinct != 4096u) {
            printf("  [FAIL] composite distinct=%u want 4096\n", distinct);
            g_fail++;
        }
    }

    /* --- 4. the XRGB8888 fallback path is UNCHANGED (C-1) ---
     * R0436 verified the firmware lays R in the LOW byte at 32-bpp; the
     * fallback keeps that expansion. 0x0->0, 0xF00 (red) -> 0x000000FF
     * (R low), 0x00F (blue) -> 0x00FF0000, 0xFFF -> 0x00FFFFFF. */
    expect_u32("xrgb8888(0x000)", expand_12_to_xrgb8888(0x000u), 0x00000000u);
    expect_u32("xrgb8888(0xF00)", expand_12_to_xrgb8888(0xF00u), 0x000000FFu);
    expect_u32("xrgb8888(0x0F0)", expand_12_to_xrgb8888(0x0F0u), 0x0000FF00u);
    expect_u32("xrgb8888(0x00F)", expand_12_to_xrgb8888(0x00Fu), 0x00FF0000u);
    expect_u32("xrgb8888(0xFFF)", expand_12_to_xrgb8888(0xFFFu), 0x00FFFFFFu);

    if (g_fail == 0) {
        printf("  [PASS] R0441 RGB565 mapping: 5 samples, 3 channels injective, "
               "4096/4096 OCS distinct, XRGB8888 fallback unchanged\n");
        return 0;
    }
    printf("  [FAIL] R0441 RGB565 mapping: %d assertion(s) failed\n", g_fail);
    return 1;
}
