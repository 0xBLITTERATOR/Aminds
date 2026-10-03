/*
 * test_pad_quirk.c - R0472, convention C-PAD3 (the Competition Pro's own
 * driver). The driver itself is SDK glue (firmware/rp2040/src/main.c) and is
 * validated on the board; what is host-testable is that the quirk claims
 * exactly one VID:PID and that its STORED descriptor yields the map the
 * device's live reports need, through the same walk and extractor every pad
 * uses.
 */
#include <stdio.h>
#include <string.h>
#include "am_pad_quirk.h"
#include "am_hid_descriptor.h"
#include "am_pad_report.h"

static int g_fail = 0, g_pass = 0;
#define CHECK(c, m) do { if (c) { g_pass++; printf("  [PASS] %s\n", m); } else { g_fail++; printf("  [FAIL] %s\n", m); } } while (0)

/* A 9-byte report in the Competition Pro's layout: 15 buttons + 1 pad bit,
 * a 4-bit hat + 4 pad bits, X, Y, Z, Rz, two Simulation bytes. */
static void rep9(uint8_t *r, uint16_t buttons, uint8_t hat, uint8_t x, uint8_t y)
{
    memset(r, 0, 9);
    r[0] = (uint8_t)(buttons & 0xFFu); r[1] = (uint8_t)((buttons >> 8) & 0x7Fu);
    r[2] = (uint8_t)(hat & 0x0Fu); r[3] = x; r[4] = y; r[5] = 0x80u; r[6] = 0x80u;
}

int main(void)
{
    am_pad_map_t m;
    uint8_t r[9];
    printf("R0472 C-PAD3: the Competition Pro quirk\n");
    CHECK(am_pad_quirk_cpro(0x0079u, 0x181Cu), "claims 0079:181c");
    CHECK(!am_pad_quirk_cpro(0x0079u, 0x0006u) && !am_pad_quirk_cpro(0x046Du, 0x181Cu)
          && !am_pad_quirk_cpro(0x0000u, 0x0000u), "and nothing else (same VID other PID, same PID other VID, zero)");
    CHECK(AM_PAD_QUIRK_CPRO_DESC_LEN == 123u && am_pad_quirk_cpro_desc[0] == 0x05u
          && am_pad_quirk_cpro_desc[122] == 0xC0u,
          "the stored descriptor is the device's 123 bytes (wDescriptorLength 0x7B in its HID descriptor), Usage Page first, End Collection last");
    CHECK(am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &m),
          "the walk accepts it");
    CHECK(m.axis_x.found && m.axis_x.bit_offset == 24u && m.axis_y.found && m.axis_y.bit_offset == 32u
          && m.x_logical_min == 0 && m.x_logical_max == 255,
          "X at bit 24 and Y at bit 32, range 0..255");
    rep9(r, 0u, 0x0Fu, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, r, 9) == 0u, "centred stick, null hat: nothing closed");
    rep9(r, 0u, 0x0Fu, 0x80u, 0x00u);
    CHECK(am_pad_report_to_sw(&m, r, 9) == AM_SW_FORWARD, "up (Y 0) is forward");
    rep9(r, 0u, 0x0Fu, 0x00u, 0xFFu);
    CHECK(am_pad_report_to_sw(&m, r, 9) == (AM_SW_LEFT | AM_SW_BACK), "down-left closes back and left");
    rep9(r, 0x0003u, 0x0Fu, 0xFFu, 0x80u);
    CHECK(am_pad_report_to_sw(&m, r, 9) == (AM_SW_RIGHT | AM_SW_BUTTON1 | AM_SW_BUTTON2),
          "right with buttons 0 and 1: right, fire 1, fire 2");
    printf("test_pad_quirk: %d PASS, %d FAIL\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
