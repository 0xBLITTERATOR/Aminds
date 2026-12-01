/*
 * am_hid_select.h - R0576 (ADR-0090 Amendment A5, RATIFIED by Francesco 2026-11-30, "a: ratifico (Recommended)"; releases/R0576_USB_Other_Pads/specs/usb_other_pads.md revision 5, section 5):
 * THE SELECTION AND THE PROJECTION of a USB HID report descriptor for the Pi's core 3 - the Pi-only piece his D6 a asked for ("un pezzo nuovo solo per il Pi; il codice condiviso e il Pico
 * non cambiano"). It wraps the SHARED, UNEDITED walk am_hid_descriptor_walk (src/hal/usbhid/): pass 1 (am_hid_select) finds the FIRST top-level Joystick (0x01:0x04) or Game Pad (0x01:0x05)
 * application collection, its candidate Report IDs and every Input report's true length, and refuses visibly what the walk would misread (SPEC W1-W8, OP-4.6); pass 2
 * (am_hid_select_project) writes, for one candidate, a byte string the walk reads right (explicit 4-byte globals, ONE Report ID item, Push/Pop expanded, foreign Input items rewritten as
 * Feature items of the same length, the first usage of each Delimiter set, the W8 repair of OP-5.3 (4)).
 * Pi-only BY ITS PLACE (src/hal/rpi4/, OP-1.3): no firmware build names it. Freestanding and pure: no static object, no table, no string, no function pointer, no call to any other unit (A5.2).
 * Compiled and linked only by the Pi image under AMINDS_USB_PAD (macro AM_CORES_USB_PAD), in the K range of ADR-0090 A5.3.
 */
#ifndef AMINDS_HAL_RPI4_AM_HID_SELECT_H
#define AMINDS_HAL_RPI4_AM_HID_SELECT_H

#include <stdint.h>
#include <stdbool.h>
#include "../usbhid/am_hid_descriptor.h"   /* the RI constants and am_pad_map_t (SPEC section 2: the one further include of a unit header, OP-3.7) */
#include "../usbhid/am_pad_report.h"

/* THE VERDICTS (SPEC OP-4.6: one per walked interface, exhaustive; the PADCLS record's low byte of `a`, OP-11.1). am_hid_select returns DRIVEN for "no refusal so far". */
typedef enum {
    AM_HID_SEL_DRIVEN = 0, AM_HID_SEL_NOTJOY = 1, AM_HID_SEL_STRUCT = 2, AM_HID_SEL_LONG = 3, AM_HID_SEL_MALFORMED = 4, AM_HID_SEL_PUSHDEEP = 5,
    AM_HID_SEL_EXTUSAGE = 6, AM_HID_SEL_FIELDBIG = 7, AM_HID_SEL_MULTIPKT = 8, AM_HID_SEL_POOLFULL = 9, AM_HID_SEL_TOORID = 10
} am_hid_sel_verdict_t;
#define AM_HID_SEL_NVERDICT 11u

/* THE BOUNDS (SPEC OP-10.3, each a convention with its reason there; No Magic) */
#define AM_HID_SEL_DESC_MAX   1024u     /* OP_DESC_MAX: a longer descriptor, or a longer projection, is LONG (R-USB-PAD-LONG) */
#define AM_HID_SEL_PUSH_MAX   4u        /* OP_PUSH_MAX: a fifth nested Push is PUSHDEEP (4 shadows, 96 bytes of the 4,096-byte chain) */
#define AM_HID_SEL_RID_MAX    4u        /* OP_RID_MAX: a fifth distinct Report ID in the selected collection is TOORID (R-USB-PAD-TOORID) */
#define AM_HID_SEL_COPY_MAX   64u       /* the report copy of OP-7.3 (b) (R0574 MJ-7.7 (b)): the selected report is at most min(MPS, 64) bytes, the ID byte included */
#define AM_HID_SEL_REP_CLAMP  0xFFFFu   /* OP-5.2: a report's Input bits saturate at 65,535, above 8 x the largest MPS (2,047 x 8 = 16,376): the clamp changes no verdict */
#define AM_HID_SEL_NOAPP      0xFFFFFFFFu   /* OP-11.1 b: no top-level collection (or a refusal of the descriptor as a whole) */
#define AM_HID_SEL_PAGE_DESKTOP 0x01u   /* HUT Table 4.1 (his D2 a): the Generic Desktop page */
#define AM_HID_SEL_USAGE_JOY    0x04u   /* Joystick (CA) */
#define AM_HID_SEL_USAGE_PAD    0x05u   /* Game Pad (CA) */

typedef struct {                        /* one candidate Report ID of the selected collection, in order of first appearance (OP-5.2) */
    uint8_t  rid;                       /* 0: the report without an ID */
    uint8_t  refusal;                   /* AM_HID_SEL_DRIVEN (none), FIELDBIG or MULTIPKT (the 64-byte copy bound), set by pass 1 */
    uint16_t length;                    /* the report's bytes, the ID byte included: (rid != 0) + ceil(bits / 8) */
} am_hid_sel_cand_t;

typedef struct {                        /* what pass 1 found (SPEC OP-5.1) */
    uint32_t app;                       /* page << 16 | usage of the selected collection, or of the FIRST top-level collection (NOTJOY), or AM_HID_SEL_NOAPP */
    uint16_t ncoll;                     /* the joystick or gamepad collections of the descriptor (0: not counted, a refusal of the descriptor as a whole) */
    uint16_t sel_start, sel_end;        /* the byte offsets of the selected Collection item and of its matching End Collection (the projection's span) */
    uint8_t  ncand;                     /* the candidates the record's cand= counts (OP-11.1's table) */
    uint8_t  bad_rid;                   /* MULTIPKT for a report longer than the MPS: the LOWEST such Report ID (0 = the report without an ID) */
    uint8_t  rsv[2];
    am_hid_sel_cand_t cand[AM_HID_SEL_RID_MAX];
} am_hid_sel_t;

/*
 * PASS 1 (SPEC OP-5.2). `replen` is the CALLER's scratch of 256 uint16 entries (the report-length table: the first 512 bytes of the projection buffer's union, OP-6.5); it is ZEROED at
 * the entry of every call (C3-2). Returns AM_HID_SEL_DRIVEN when nothing is refused so far (the caller then projects each candidate whose `refusal` is DRIVEN), else the verdict.
 */
am_hid_sel_verdict_t am_hid_select(const uint8_t *desc, uint16_t len, uint16_t mps, am_hid_sel_t *info, uint16_t *replen);

/*
 * PASS 2 (SPEC OP-5.3) for the candidate Report ID `rid` of the collection `info` selected: fills `proj` (at most `proj_cap` bytes) and *plen; *rewrote is set to 1 when the projector
 * rewrote something (px_prj, OP-11.2: a Feature rewrite, a dropped Report ID, Delimiter or alternative, a Pop snapshot, a Logical Maximum item of the W8 repair). Returns
 * AM_HID_SEL_DRIVEN, or AM_HID_SEL_LONG when the output would exceed proj_cap (the walk is then not run on it).
 */
am_hid_sel_verdict_t am_hid_select_project(const uint8_t *desc, uint16_t len, const am_hid_sel_t *info, uint8_t rid, uint8_t *proj, uint16_t proj_cap, uint16_t *plen,
                                           uint8_t *rewrote);

#endif /* AMINDS_HAL_RPI4_AM_HID_SELECT_H */
