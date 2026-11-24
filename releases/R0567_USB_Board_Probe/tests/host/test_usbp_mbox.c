/*
 * test_usbp_mbox.c - R0567 Gate 3, T-MBOX (spec 11; AT-4). Model in force: Opus 5.5.
 *
 * The REAL am_fb_rpi4_probe_property (am_fb_rpi4.c, built with -DAM_USB_PROBE) through R0550's harness (releases/R0550_Presented_Area/
 * tests/host/common.sh build_driver: the scratch copy of the driver with mbox_call forwarded to am_test_mbox), run by run_usbp_mbox.sh.
 *   - it posts exactly {0x0000001C, 0, tag, 4, req_word, value_in, 0} (seven words: mbox_begin's two, the tag's four, the end tag) for
 *     the firmware revision (0x00000001, 0, 0), the board revision (0x00010002, 0, 0) and the notify's two forms (0x00030058, 0 and 4,
 *     0x00100000);
 *   - it copies words 1, 4 and 5 out when the fake firmware answers 0x80000000, when it answers 0x80000001, and when it leaves the tag's
 *     bit 31 clear;
 *   - built with -DAM_CORES_FLIP: with g_fb_mbox_closed set it returns 0 and posts nothing.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "am_fb_rpi4.h"

void uart0_puts(const char *s) { (void)s; }

static uint32_t posted[16];
static int nposted, ncalls;
static uint32_t ans_code, ans_tagw, ans_val;

int am_test_mbox(volatile uint32_t *m)
{
    int i;

    ncalls++;
    nposted = (int)(m[0] / 4u);
    for (i = 0; i < nposted && i < 16; i++) posted[i] = m[i];
    m[1] = ans_code;
    m[4] = ans_tagw;
    m[5] = ans_val;
    return m[1] == 0x80000000u;
}

static int bad, n;
#define CHECK(c, ...) do { n++; if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); bad++; } } while (0)

static void one(uint32_t tag, uint32_t req, uint32_t vin, uint32_t code, uint32_t tagw, uint32_t val, const char *what)
{
    uint32_t c = 0xAAAAAAAAu, t = 0xAAAAAAAAu, v = 0xAAAAAAAAu;
    const uint32_t want[7] = { 0x0000001Cu, 0u, tag, 4u, req, vin, 0u };
    int r, k, same = 1;

    ans_code = code; ans_tagw = tagw; ans_val = val; ncalls = 0; nposted = 0;
    r = am_fb_rpi4_probe_property(tag, req, vin, &c, &t, &v);
    CHECK(r == 1, "%s: returned %d, want 1 (the transport ran)", what, r);
    CHECK(ncalls == 1 && nposted == 7, "%s: %d call(s), %d words posted, want 1 and 7", what, ncalls, nposted);
    for (k = 0; k < 7; k++) if (posted[k] != want[k]) same = 0;
    CHECK(same, "%s: the message is not {0x1C, 0, 0x%08x, 4, %u, 0x%08x, 0}", what, tag, req, vin);
    CHECK(c == code && t == tagw && v == val, "%s: copied out 0x%08x 0x%08x 0x%08x, want 0x%08x 0x%08x 0x%08x", what, c, t, v, code, tagw, val);
    if (!bad) printf("  [PASS] %s\n", what);
}

int main(void)
{
    printf("=== R0567 T-MBOX: am_fb_rpi4_probe_property through the driver's one transport (spec 5.2) ===\n");
    one(0x00000001u, 0u, 0u, 0x80000000u, 0x80000004u, 0x6738A1B2u, "firmware revision (0x00000001, 0, 0), success");
    one(0x00010002u, 0u, 0u, 0x80000000u, 0x80000004u, 0x00A03115u, "board revision (0x00010002, 0, 0), success");
    one(0x00030058u, 0u, 0x00100000u, 0x80000000u, 0x80000004u, 0x00100000u, "notify form A (0x00030058, 0, 0x00100000), success");
    one(0x00030058u, 4u, 0x00100000u, 0x80000000u, 0x80000004u, 0x00100000u, "notify form B (0x00030058, 4, 0x00100000), success");
    one(0x00030058u, 0u, 0x00100000u, 0x80000001u, 0x00000000u, 0x00100000u, "notify form A, the firmware answers 0x80000001: copied out all the same");
    one(0x00030058u, 4u, 0x00100000u, 0x80000000u, 0x00000004u, 0x00100000u, "notify form B, the tag's bit 31 left clear: copied out all the same");
#ifdef AM_CORES_FLIP
    {
        uint32_t c = 0x11111111u, t = 0x22222222u, v = 0x33333333u;
        int r;
        g_fb_mbox_closed = 1;
        ncalls = 0;
        r = am_fb_rpi4_probe_property(0x00030058u, 0u, 0x00100000u, &c, &t, &v);
        CHECK(r == 0 && ncalls == 0, "after the handover: returned %d with %d post(s), want 0 and none", r, ncalls);
        CHECK(c == 0x11111111u && t == 0x22222222u && v == 0x33333333u, "after the handover: an output was written");
        if (!bad) printf("  [PASS] g_fb_mbox_closed set: returns 0, posts nothing\n");
        g_fb_mbox_closed = 0;
    }
#endif
    printf("T-MBOX: %d checks, %d failures\n", n, bad);
    return bad ? 1 : 0;
}
