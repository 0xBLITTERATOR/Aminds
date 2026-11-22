/*
 * am_hid_descriptor.h - walk a USB HID report descriptor and find the
 * fields an Amiga joystick needs: one hat switch and two buttons.
 *
 * R0472, against ADR-0034 Amendment A1 revision 8 (RATIFIED 2026-09-19).
 *
 * WHY THIS EXISTS AT ALL, since TinyUSB ships a parser. Three reasons,
 * each read from the SDK rather than argued:
 *
 *   1. tuh_hid_report_info_t is {report_id, usage, usage_page} and the
 *      two length fields are COMMENTED OUT with a TODO
 *      (hid_host.h:50-58). It cannot say where a field sits.
 *   2. The parser's own report_size / report_count accumulation is
 *      commented out too (hid_host.c:653-654).
 *   3. It advances with a raw `desc_report += size` - see the trap
 *      below.
 *
 * And its own header says the conclusion at hid_host.h:87: "For
 * complicated report, application should write its own parser."
 *
 * THE TRAP, and it is the sharpest edge in this release. The item
 * prefix is {size:2, type:2, tag:4} ("Report Item 6.2.2.2 USB HID
 * 1.11", quoted in TinyUSB's parser). THE SIZE FIELD IS NOT A BYTE
 * COUNT: it encodes 0, 1, 2 or 4 bytes, with the value 3 meaning FOUR.
 * That is proved inside TinyUSB's own header rather than taken from the
 * USB HID specification, which is NOT in this repository:
 * HID_REPORT_ITEM emits the prefix followed by HID_REPORT_DATA_##size,
 * and _3 is U32_TO_U8S_LE (hid.h:594-600).
 *
 * A walk that copies the SDK's `+= size` desynchronises on the first
 * four-byte item - and would usually APPEAR to work, since most pad
 * descriptors contain none. It would then fail on one unusual device,
 * months later. Hence acceptance criterion D2.
 *
 * PURE AND TOTAL: bytes in, a field map out. No SDK, no libc, no
 * allocation, every loop bounded. That is what makes the hardest piece
 * of this milestone's firmware fully host-testable.
 */
#ifndef AM_HID_DESCRIPTOR_H
#define AM_HID_DESCRIPTOR_H

#include <stdint.h>
#include <stdbool.h>

/* Item types and tags - values read from hid.h:604-729, not invented. */
#define AM_RI_TYPE_MAIN            0u
#define AM_RI_TYPE_GLOBAL          1u
#define AM_RI_TYPE_LOCAL           2u

#define AM_RI_MAIN_INPUT           8u
#define AM_RI_MAIN_OUTPUT          9u
#define AM_RI_MAIN_COLLECTION      10u
#define AM_RI_MAIN_FEATURE         11u
#define AM_RI_MAIN_COLLECTION_END  12u

#define AM_RI_GLOBAL_USAGE_PAGE    0u
#define AM_RI_GLOBAL_LOGICAL_MIN   1u
#define AM_RI_GLOBAL_LOGICAL_MAX   2u
#define AM_RI_GLOBAL_REPORT_SIZE   7u
#define AM_RI_GLOBAL_REPORT_ID     8u
#define AM_RI_GLOBAL_REPORT_COUNT  9u

#define AM_RI_LOCAL_USAGE          0u
#define AM_RI_LOCAL_USAGE_MIN      1u
#define AM_RI_LOCAL_USAGE_MAX      2u

/* Usage pages and usages - hid.h:747-795. */
#define AM_HID_PAGE_DESKTOP        0x01u
#define AM_HID_PAGE_BUTTON         0x09u
#define AM_HID_USAGE_HAT_SWITCH    0x39u
#define AM_HID_USAGE_X             0x30u   /* Generic Desktop X - hid.h */
#define AM_HID_USAGE_Y             0x31u   /* Generic Desktop Y - hid.h */

/* How many usages may queue up before one MAIN item consumes them.
 * A bound, not a limit anyone reaches: a pad declaring more than this
 * many distinct usages in one run still parses, it simply stops
 * remembering the surplus, and the two fields we want come first in
 * every descriptor shape seen. */
#define AM_HID_USAGE_QUEUE 16u

typedef struct am_pad_field {
    uint16_t bit_offset;     /* from the start of the report's DATA */
    uint8_t  bit_size;
    bool     found;
} am_pad_field_t;

typedef struct am_pad_map {
    bool           ok;             /* a usable device: hat + two buttons */
    uint8_t        report_id;      /* 0 when the descriptor declares none */
    am_pad_field_t hat;
    int32_t        hat_logical_min;   /* READ, never assumed - see below */
    int32_t        hat_logical_max;
    am_pad_field_t button[2];
    /*
     * C-PAD1 AS EXTENDED BY FRANCESCO, 2026-10-03 ("continua", answering
     * the recommendation to read the X/Y axes): a stick that drives the
     * Generic Desktop X and Y axes - the Speedlink COMPETITION PRO EXTRA
     * USB does, its hat never moving - is read too. Each axis keeps its
     * own logical range, read like the hat's, never assumed.
     */
    am_pad_field_t axis_x;
    int32_t        x_logical_min;
    int32_t        x_logical_max;
    am_pad_field_t axis_y;
    int32_t        y_logical_min;
    int32_t        y_logical_max;
} am_pad_map_t;

/*
 * Walk `desc`. Returns true when a usable map was produced, which is
 * the same condition as `out->ok`; the return value exists so a caller
 * can branch without reading the struct.
 *
 * THE HAT'S LOGICAL RANGE IS READ FROM THE DESCRIPTOR. Hats are
 * commonly 0..7, but 1..8 exists, and assuming the base would rotate
 * every direction by one - silently, and on some devices only. That is
 * acceptance criterion D5.
 *
 * NEVER GUESSES. A descriptor with neither a hat nor an X/Y axis pair,
 * or with fewer than two buttons, yields ok == false. The declared mapping supports the narrow
 * case and refuses the rest visibly (C-PAD1); a best-effort guess was
 * rejected at Gate 1 because a wrong one moves a guest's joystick on
 * its own.
 */
bool am_hid_descriptor_walk(const uint8_t *desc, uint16_t len,
                            am_pad_map_t *out);

#endif /* AM_HID_DESCRIPTOR_H */
