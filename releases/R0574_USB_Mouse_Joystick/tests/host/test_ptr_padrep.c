/*
 * test_ptr_padrep.c - R0574 Gate 3 (tests first), T-PADREP (spec revision 3, MJ-13.1 T-PADREP, MJ-7.8, MJ-5.8, MJ-19.1, MJ-19.3):
 * am_pad_report_to_sw, the pad's report decoder, on the map of the Competition Pro's STORED 123-byte descriptor, against EVERY vector of
 * MJ-7.8, and on two further descriptors (a Report ID one made from HID 1.11 Appendix D.1's joystick, and one with bSize-3 four-byte items).
 *
 * EVERY EXPECTED VALUE IS TYPED BY HAND from the descriptor's declared fields (the arithmetic is in the comments); none is computed by the
 * unit under test, and the map's own fields are asserted first, so that a vector cannot pass because the walk drifted the same way.
 * The units are NOT edited by R0574 (MJ-1.3): this test runs on the base tree too, and passes there (it judges unedited units;
 * its power is the typed vectors, shown by the vector mutant in run_base_fail_ptr_a.sh).
 * Built with: src/hal/usbhid/am_hid_descriptor.c am_pad_quirk.c am_pad_report.c, -I src/hal/usbhid -I include.
 * A compile switch -DT_MUTANT_VECTOR flips ONE typed expectation (the X=63 vector) so that the run must FAIL (the mutant's kill).
 */
#include "am_hid_descriptor.h"
#include "am_pad_report.h"
#include "am_pad_quirk.h"
#include <stdio.h>
#include <string.h>

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

#define SW_F AM_SW_FORWARD
#define SW_B AM_SW_BACK
#define SW_L AM_SW_LEFT
#define SW_R AM_SW_RIGHT
#define SW_1 AM_SW_BUTTON1
#define SW_2 AM_SW_BUTTON2

typedef struct { const char *what; uint8_t rep[9]; uint16_t len; uint8_t want; } vec_t;

/* the Competition Pro's report, 9 bytes: [0..1] 15 buttons (bit 0 = button 1) and a constant bit; [2] low nibble = the hat (0x0F null), high nibble constant;
 * [3] X, [4] Y, [5] Z, [6] Rz, [7] Accelerator, [8] Brake (MJ-7.8). Where a vector ends in "..." the other bytes are the neutral vector's. */
#define N0 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00
static const vec_t CP[] = {
    { "neutral",                       { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "X=0 (left)",                    { 0x00, 0x00, 0x0F, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_L },
    /* the threshold: quarter = (255 - 0) / 4 = 63 (integer): low closes at v <= 0 + 63, high at v >= 255 - 63 = 192 */
    { "X=63 (low edge)",               { 0x00, 0x00, 0x0F, 0x3F, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9,
#ifdef T_MUTANT_VECTOR
      0x00 },
#else
      SW_L },
#endif
    { "X=64 (inside)",                 { 0x00, 0x00, 0x0F, 0x40, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "X=255 (right)",                 { 0x00, 0x00, 0x0F, 0xFF, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_R },
    { "X=192 (high edge)",             { 0x00, 0x00, 0x0F, 0xC0, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_R },
    { "X=191 (inside)",                { 0x00, 0x00, 0x0F, 0xBF, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "Y=0 (forward)",                 { 0x00, 0x00, 0x0F, 0x80, 0x00, 0x80, 0x80, 0x00, 0x00 }, 9, SW_F },
    { "Y=63 (low edge)",               { 0x00, 0x00, 0x0F, 0x80, 0x3F, 0x80, 0x80, 0x00, 0x00 }, 9, SW_F },
    { "Y=64 (inside)",                 { 0x00, 0x00, 0x0F, 0x80, 0x40, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "Y=255 (back)",                  { 0x00, 0x00, 0x0F, 0x80, 0xFF, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B },
    { "Y=192 (high edge)",             { 0x00, 0x00, 0x0F, 0x80, 0xC0, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B },
    { "Y=191 (inside)",                { 0x00, 0x00, 0x0F, 0x80, 0xBF, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "X=0 Y=0 (left+forward)",        { 0x00, 0x00, 0x0F, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00 }, 9, SW_L | SW_F },
    { "X=255 Y=255 (right+back)",      { 0x00, 0x00, 0x0F, 0xFF, 0xFF, 0x80, 0x80, 0x00, 0x00 }, 9, SW_R | SW_B },
    { "button 1",                      { 0x01, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_1 },
    { "button 2",                      { 0x02, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_2 },
    { "buttons 1+2",                   { 0x03, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_1 | SW_2 },
    { "button 3 (not mapped)",         { 0x04, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "button 9 (not mapped)",         { 0x00, 0x01, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "all other buttons (not mapped)", { 0xFC, 0xFF, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "fire + left + forward",         { 0x01, 0x00, 0x0F, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00 }, 9, SW_1 | SW_L | SW_F },
    /* Z, Rz, the Simulation bytes are not mapped: they move nothing */
    { "Z and Rz at the ends",          { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x00, 0xFF, 0x00, 0x00 }, 9, 0x00 },
    { "Accelerator and Brake full",    { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0xFF, 0xFF }, 9, 0x00 },
    /* the hat: a 4-bit field at bit 16, logical 0..7 (min 0): value v closes hat_to_switches(v - 0): 0 fwd, 1 fwd+right, 2 right, 3 back+right,
     * 4 back, 5 back+left, 6 left, 7 fwd+left; 8 and above (inside the nibble, outside the logical range) closes nothing; 0x0F is the null state */
    { "hat 0",                         { 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_F },
    { "hat 1",                         { 0x00, 0x00, 0x01, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_F | SW_R },
    { "hat 2",                         { 0x00, 0x00, 0x02, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_R },
    { "hat 3",                         { 0x00, 0x00, 0x03, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B | SW_R },
    { "hat 4",                         { 0x00, 0x00, 0x04, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B },
    { "hat 5",                         { 0x00, 0x00, 0x05, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B | SW_L },
    { "hat 6",                         { 0x00, 0x00, 0x06, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_L },
    { "hat 7",                         { 0x00, 0x00, 0x07, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_F | SW_L },
    { "hat 8 (outside the range)",     { 0x00, 0x00, 0x08, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "hat 0 with the stick forward+left (ORed)", { 0x00, 0x00, 0x04, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00 }, 9, SW_B | SW_L | SW_F },
    /* the high nibble of byte 2 is constant padding: it must not reach the hat (bit 20 is outside the 4-bit field) */
    { "hat null with the pad nibble set", { 0x00, 0x00, 0xFF, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, 0x00 },
    { "hat 2 with the pad nibble set", { 0x00, 0x00, 0xF2, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 }, 9, SW_R },
    /* short reports: a field not carried is ABSENT, never zero (the unit's rule, MJ-7.8) */
    { "len 3: buttons + hat only",     { 0x00, 0x00, 0x0F }, 3, 0x00 },
    { "len 3 with button 1",           { 0x01, 0x00, 0x0F }, 3, SW_1 },
    { "len 1: button 1 only",          { 0x01 }, 1, SW_1 },
    { "len 1: no button",              { 0x00 }, 1, 0x00 },
    { "len 4: X present, Y absent",    { 0x00, 0x00, 0x0F, 0x00 }, 4, SW_L },
    { "len 5: X and Y present",        { 0x00, 0x00, 0x0F, 0x00, 0x00 }, 5, SW_L | SW_F },
    { "len 2: hat absent (not zero)",  { 0x00, 0x00 }, 2, 0x00 },
};

static void competition_pro(void)
{
    am_pad_map_t m;
    unsigned i;
    bool r = am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &m);

    CHECK(AM_PAD_QUIRK_CPRO_DESC_LEN == 123u && AM_PAD_QUIRK_CPRO_VID == 0x0079u && AM_PAD_QUIRK_CPRO_PID == 0x181Cu, "the stored descriptor is 123 bytes, 0x0079:0x181C");
    CHECK(r && m.ok, "the walk of the 123 bytes returns true and ok");
    CHECK(m.report_id == 0u, "no Report ID");
    CHECK(m.hat.found && m.hat.bit_offset == 16u && m.hat.bit_size == 4u && m.hat_logical_min == 0 && m.hat_logical_max == 7, "hat {16, 4}, logical 0..7");
    CHECK(m.button[0].found && m.button[0].bit_offset == 0u && m.button[0].bit_size == 1u, "button[0] {0, 1}");
    CHECK(m.button[1].found && m.button[1].bit_offset == 1u && m.button[1].bit_size == 1u, "button[1] {1, 1}");
    CHECK(m.axis_x.found && m.axis_x.bit_offset == 24u && m.axis_x.bit_size == 8u && m.x_logical_min == 0 && m.x_logical_max == 255, "axis_x {24, 8}, 0..255");
    CHECK(m.axis_y.found && m.axis_y.bit_offset == 32u && m.axis_y.bit_size == 8u && m.y_logical_min == 0 && m.y_logical_max == 255, "axis_y {32, 8}, 0..255");
    for (i = 0u; i < sizeof CP / sizeof CP[0]; i++) {
        uint8_t got = am_pad_report_to_sw(&m, CP[i].rep, CP[i].len);
        CHECK(got == CP[i].want, "CPro vector '%s': want 0x%02X got 0x%02X", CP[i].what, CP[i].want, got);
    }
    CHECK(sizeof CP / sizeof CP[0] >= 40u, "the vector table is the whole of MJ-7.8 (%zu vectors)", sizeof CP / sizeof CP[0]);
    /* a zero-length report is never decoded by the glue (MJ-7.7 (a)); the unit itself reads every field as absent: nothing closed */
    CHECK(am_pad_report_to_sw(&m, CP[0].rep, 0u) == 0x00u, "len 0: nothing closed (every field absent)");
    CHECK(am_pad_report_to_sw(NULL, CP[0].rep, 9u) == 0u && am_pad_report_to_sw(&m, NULL, 9u) == 0u, "a null map or report closes nothing");
    /* a map that is not ok closes nothing, whatever the report says */
    { am_pad_map_t bad = m; bad.ok = false; CHECK(am_pad_report_to_sw(&bad, CP[1].rep, 9u) == 0u, "a map with ok == false closes nothing"); }
}

/* ---- HID 1.11 Appendix D.1 (the example joystick, PDF p.74, text layer lines 3195 ff.), with a Report ID declared after the Application collection.
 * Two deliberate departures, named: Push/Pop and the Throttle are left out (the walk ignores Push and Pop, so they could only confuse the expected map: this test
 * judges the units' two load-bearing rules - the Report ID byte and the signed logical range - not the example's fidelity), and the second pair of button usages
 * is written Usage Minimum 3 / Usage Maximum 4 (the printed text repeats "Usage Minimum"). Encoded by hand:
 *   05 01 Usage Page (Generic Desktop)     09 04 Usage (Joystick)          A1 01 Collection (Application)      85 01 Report ID (1)
 *   05 01 Usage Page (Generic Desktop)     09 01 Usage (Pointer)           A1 00 Collection (Physical)
 *   15 81 Logical Minimum (-127)           25 7F Logical Maximum (127)     75 08 Report Size (8)               95 02 Report Count (2)
 *   09 30 Usage (X)  09 31 Usage (Y)       81 02 Input (Data,Var,Abs)                                           -> X at bit 0, Y at bit 8
 *   09 39 Usage (Hat switch)  15 00  25 03  35 00  46 0E 01 (Physical Maximum 270)  65 14 (Unit degrees)  95 01  75 04  81 42 -> hat at bit 16, 4 bits, 0..3
 *   15 00  25 01  95 02  75 01  05 09 Usage Page (Buttons)  19 01  29 02  65 00  81 02                         -> buttons 1, 2 at bits 20, 21
 *   C0 End Collection   19 03  29 04  81 02                                                                      -> buttons 3, 4 at bits 22, 23 (not mapped)
 *   C0 End Collection
 * The report is [id, X, Y, hat | buttons << 4]: 4 bytes. */
static const uint8_t D1[] = {
    0x05, 0x01, 0x09, 0x04, 0xA1, 0x01, 0x85, 0x01,
    0x05, 0x01, 0x09, 0x01, 0xA1, 0x00,
    0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02,
    0x09, 0x30, 0x09, 0x31, 0x81, 0x02,
    0x09, 0x39, 0x15, 0x00, 0x25, 0x03, 0x35, 0x00, 0x46, 0x0E, 0x01, 0x65, 0x14, 0x95, 0x01, 0x75, 0x04, 0x81, 0x42,
    0x15, 0x00, 0x25, 0x01, 0x95, 0x02, 0x75, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x65, 0x00, 0x81, 0x02,
    0xC0, 0x19, 0x03, 0x29, 0x04, 0x81, 0x02,
    0xC0
};
static const vec_t D1V[] = {
    /* signed 8-bit axes, logical -127..127: quarter = (127 + 127) / 4 = 63; low closes at v <= -127 + 63 = -64, high at v >= 127 - 63 = 64 */
    { "D.1 centred, hat null",            { 0x01, 0x00, 0x00, 0x0F }, 4, 0x00 },
    { "D.1 X = -64 (0xC0): left",         { 0x01, 0xC0, 0x00, 0x0F }, 4, SW_L },
    { "D.1 X = -63 (0xC1): inside",       { 0x01, 0xC1, 0x00, 0x0F }, 4, 0x00 },
    { "D.1 X = -127 (0x81): left",        { 0x01, 0x81, 0x00, 0x0F }, 4, SW_L },
    { "D.1 X = 64 (0x40): right",         { 0x01, 0x40, 0x00, 0x0F }, 4, SW_R },
    { "D.1 X = 63 (0x3F): inside",        { 0x01, 0x3F, 0x00, 0x0F }, 4, 0x00 },
    { "D.1 X = 127 (0x7F): right",        { 0x01, 0x7F, 0x00, 0x0F }, 4, SW_R },
    { "D.1 Y = -64: forward",             { 0x01, 0x00, 0xC0, 0x0F }, 4, SW_F },
    { "D.1 Y = 64: back",                 { 0x01, 0x00, 0x40, 0x0F }, 4, SW_B },
    { "D.1 hat 0 (forward)",              { 0x01, 0x00, 0x00, 0x00 }, 4, SW_F },
    { "D.1 hat 1",                        { 0x01, 0x00, 0x00, 0x01 }, 4, SW_F | SW_R },
    { "D.1 hat 2",                        { 0x01, 0x00, 0x00, 0x02 }, 4, SW_R },
    { "D.1 hat 3",                        { 0x01, 0x00, 0x00, 0x03 }, 4, SW_B | SW_R },
    { "D.1 hat 4 (outside 0..3)",         { 0x01, 0x00, 0x00, 0x04 }, 4, 0x00 },
    { "D.1 button 1 (bit 20)",            { 0x01, 0x00, 0x00, 0x1F }, 4, SW_1 },
    { "D.1 button 2 (bit 21)",            { 0x01, 0x00, 0x00, 0x2F }, 4, SW_2 },
    { "D.1 button 3 (bit 22, not mapped)", { 0x01, 0x00, 0x00, 0x4F }, 4, 0x00 },
    { "D.1 button 4 (bit 23, not mapped)", { 0x01, 0x00, 0x00, 0x8F }, 4, 0x00 },
    /* the Report ID byte is skipped ONCE: without that every field moves by eight bits (the walk's offsets are within the DATA) */
    { "D.1 id byte 0xFF is skipped, not read as X", { 0xFF, 0x00, 0x00, 0x0F }, 4, 0x00 },
    { "D.1 id byte skipped: X read from byte 1", { 0x01, 0xC0, 0xC0, 0x0F }, 4, SW_L | SW_F },
    /* short reports: the unit judges each axis that is present (px and py separately), an absent field is never zero */
    { "D.1 len 2: id and X only",         { 0x01, 0xC0 }, 2, SW_L },
    { "D.1 len 3: id, X, Y",              { 0x01, 0xC0, 0xC0 }, 3, SW_L | SW_F },
    { "D.1 len 1: the id only",           { 0x01 }, 1, 0x00 },
};
static void appendix_d1(void)
{
    am_pad_map_t m;
    unsigned i;
    bool r = am_hid_descriptor_walk(D1, (uint16_t)sizeof D1, &m);

    CHECK(r && m.ok, "D.1 with a Report ID: the walk accepts it");
    CHECK(m.report_id == 1u, "the Report ID is 1");
    CHECK(m.axis_x.found && m.axis_x.bit_offset == 0u && m.axis_x.bit_size == 8u && m.x_logical_min == -127 && m.x_logical_max == 127, "X {0, 8}, -127..127");
    CHECK(m.axis_y.found && m.axis_y.bit_offset == 8u && m.axis_y.bit_size == 8u && m.y_logical_min == -127 && m.y_logical_max == 127, "Y {8, 8}, -127..127");
    CHECK(m.hat.found && m.hat.bit_offset == 16u && m.hat.bit_size == 4u && m.hat_logical_min == 0 && m.hat_logical_max == 3, "hat {16, 4}, 0..3");
    CHECK(m.button[0].found && m.button[0].bit_offset == 20u && m.button[0].bit_size == 1u, "button[0] {20, 1}");
    CHECK(m.button[1].found && m.button[1].bit_offset == 21u && m.button[1].bit_size == 1u, "button[1] {21, 1}");
    for (i = 0u; i < sizeof D1V / sizeof D1V[0]; i++) {
        uint8_t got = am_pad_report_to_sw(&m, D1V[i].rep, D1V[i].len);
        CHECK(got == D1V[i].want, "D.1 vector '%s': want 0x%02X got 0x%02X", D1V[i].what, D1V[i].want, got);
    }
    CHECK(am_pad_report_to_sw(&m, D1V[0].rep, 0u) == 0x00u, "D.1 len 0: nothing closed (the id byte is absent)");
}

/* ---- bSize-3 (four-byte) items: Logical Minimum 17 and Logical Maximum 27 carry 4 data bytes (size code 3). Encoded by hand:
 *   05 01 09 05 A1 01                                   Generic Desktop, Gamepad, Application collection
 *   05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02      two buttons at bits 0, 1
 *   75 06 95 01 81 03                                    6 constant bits (bits 2..7)
 *   05 01 09 30 09 31                                    Generic Desktop X, Y
 *   17 81 FF FF FF   Logical Minimum, 4 bytes: 0xFFFFFF81 = -127  (signed, little-endian)
 *   27 7F 00 00 00   Logical Maximum, 4 bytes: 127
 *   75 08 95 02 81 02                                    X at bit 8, Y at bit 16
 *   C0
 * quarter = 254 / 4 = 63: low at v <= -64, high at v >= 64. No hat. */
static const uint8_t BS3[] = {
    0x05, 0x01, 0x09, 0x05, 0xA1, 0x01,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x02, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02, 0x81, 0x02,
    0x75, 0x06, 0x95, 0x01, 0x81, 0x03,
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
    0x17, 0x81, 0xFF, 0xFF, 0xFF,
    0x27, 0x7F, 0x00, 0x00, 0x00,
    0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
    0xC0
};
static const vec_t BS3V[] = {
    { "bSize3 neutral",      { 0x00, 0x00, 0x00 }, 3, 0x00 },
    { "bSize3 buttons 1+2",  { 0x03, 0x00, 0x00 }, 3, SW_1 | SW_2 },
    { "bSize3 X = -64",      { 0x00, 0xC0, 0x00 }, 3, SW_L },
    { "bSize3 X = -63",      { 0x00, 0xC1, 0x00 }, 3, 0x00 },
    { "bSize3 X = 64",       { 0x00, 0x40, 0x00 }, 3, SW_R },
    { "bSize3 X = 63",       { 0x00, 0x3F, 0x00 }, 3, 0x00 },
    { "bSize3 Y = -64",      { 0x00, 0x00, 0xC0 }, 3, SW_F },
    { "bSize3 Y = 64",       { 0x00, 0x00, 0x40 }, 3, SW_B },
    { "bSize3 fire + right + back", { 0x01, 0x7F, 0x7F }, 3, SW_1 | SW_R | SW_B },
};
static void bsize3(void)
{
    am_pad_map_t m;
    unsigned i;
    bool r = am_hid_descriptor_walk(BS3, (uint16_t)sizeof BS3, &m);

    CHECK(r && m.ok, "the descriptor with four-byte items: the walk accepts it");
    CHECK(m.report_id == 0u && !m.hat.found, "no Report ID, no hat");
    CHECK(m.x_logical_min == -127 && m.x_logical_max == 127 && m.y_logical_min == -127 && m.y_logical_max == 127,
          "four-byte logical limits read signed and whole: -127..127 (got %d..%d, %d..%d)", (int)m.x_logical_min, (int)m.x_logical_max, (int)m.y_logical_min, (int)m.y_logical_max);
    CHECK(m.axis_x.found && m.axis_x.bit_offset == 8u && m.axis_y.found && m.axis_y.bit_offset == 16u && m.axis_x.bit_size == 8u && m.axis_y.bit_size == 8u, "X at 8, Y at 16, 8 bits each");
    CHECK(m.button[0].found && m.button[0].bit_offset == 0u && m.button[1].found && m.button[1].bit_offset == 1u, "buttons at bits 0 and 1");
    for (i = 0u; i < sizeof BS3V / sizeof BS3V[0]; i++) {
        uint8_t got = am_pad_report_to_sw(&m, BS3V[i].rep, BS3V[i].len);
        CHECK(got == BS3V[i].want, "bSize3 vector '%s': want 0x%02X got 0x%02X", BS3V[i].what, BS3V[i].want, got);
    }
    /* a descriptor cut in the middle of an item is never read past: the walk stops, and without the fields it needs it refuses */
    { am_pad_map_t t; bool rr = am_hid_descriptor_walk(BS3, 40u, &t); CHECK(!rr && !t.ok, "a descriptor truncated inside the four-byte item: refused, no overread"); }
    { am_pad_map_t t; bool rr = am_hid_descriptor_walk(BS3, 0u, &t); CHECK(!rr && !t.ok, "an empty descriptor: refused"); }
    { am_pad_map_t t; CHECK(!am_hid_descriptor_walk(NULL, 10u, &t) && !am_hid_descriptor_walk(BS3, 10u, NULL), "a null descriptor or a null map: refused"); }
}

int main(void)
{
    int f0;
    printf("=== R0574 T-PADREP: am_pad_report_to_sw against every typed vector of MJ-7.8, D.1 with a Report ID, four-byte items ===\n");
    f0 = fails; competition_pro();
    printf("  [%s] the Competition Pro: the walk's fields and every typed vector of MJ-7.8\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; appendix_d1();
    printf("  [%s] HID Appendix D.1 with a Report ID: the id byte skipped once, signed 8-bit axes\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; bsize3();
    printf("  [%s] four-byte (bSize 3) items: whole and signed, truncation never overread\n", fails > f0 ? "FAIL" : "PASS");
    printf("T-PADREP: %d checks, %d PASS, %d FAIL\n[%s] T-PADREP\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
