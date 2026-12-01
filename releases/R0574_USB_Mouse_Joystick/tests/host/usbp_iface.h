/*
 * usbp_iface.h - R0574 Gate 3, T-PTR (set B): THE NAMES THIS TEST ASSUMES. Everything the spec names (usbh_ptr_*, usbh_kbd_*, the cell ptt at 10,368, stat.pt[29] with MJ-12.2's
 * indices, the pipe record's field pk, USBH_WHY_PTR, the note and HID record texts) is used by that name. The few things the spec does not name are macros here, so that the code
 * fork can adapt them in ONE place (tests/host/INTERFACE_NOTES_B.txt lists each with its default).
 */
#ifndef R0574_USBP_IFACE_H
#define R0574_USBP_IFACE_H

#include "usb_host.h"
#include "usb_cells.h"

/* the glue's state inside usbh_state, the pattern of R0573's S.kb (usbh_kbd_t kb; uint32_t kb[USB_KB_N]): MJ-4.8 says "usbh_state gains the glue's state" without naming it */
#ifndef PTS
#define PTS (usbh_state.ptr)
#endif
#ifndef PT
#define PT(i) (PTS.pt[(i)])                 /* the LIVE counters, indices of MJ-12.2 (the snapshot is usb_cells_t.stat.pt[], same indices) */
#endif
#ifndef PEND_LEN
#define PEND_LEN() ((uint32_t)PTS.pend_len)  /* the pending slot's length (MJ-8.10 (1)): 0 empty */
#endif
#ifndef PTS_SET_DUE
/* make the floor and the repeat both due at the next tick (the deadlines in the past); used by the one scenario that tests that each room test reads free separately (MJ-8.5) */
#define PTS_SET_DUE() do { PTS.next_floor = 0u; PTS.next_stat = 0u; } while (0)
#endif
#ifndef PTS_HOLD_OFF
/* push both deadlines far away (the floor and the repeat quiet), used to make a prefill and a report land in one worker step without a floor between */
#define PTS_HOLD_OFF() do { PTS.next_floor = PTS.next_floor + 54000000ull; PTS.next_stat = PTS.next_stat + 54000000ull; } while (0)
#endif

/* stat.pt[] and the live counters: MJ-12.2 (spec order), TP_ prefixed so that the glue's own enum names cannot clash */
enum { TP_REP = 0, TP_SHORT, TP_LOST, TP_FR, TP_FLOOR, TP_STAT, TP_DEFER, TP_DROP, TP_HOLD, TP_PROT_OK, TP_PROT_STALL, TP_PROT_FAIL, TP_MOUNT, TP_UNMOUNT, TP_SKIP,
       TD_REP, TD_CHG, TD_LOST, TD_DROP, TD_HOLD, TD_MOUNT, TD_UNMOUNT, TD_UNSUP, TD_NAMED, TD_OTHER, TD_MAP, TP_PARK, TP_UNPARK, TP_PDROP, TP_N };

/* ptt (MJ-4.2): at 10,368 from the block's start, 128 bytes: magic u32 at 0, state u32 at 4, vid u16 at 8, pid u16 at 10, maplen u32 at 12, map[64] at 16 */
#define PTT_OFF   10368u
#define PTT_MAGIC 0x50545431u

/* a hook the glue calls between the mouse room test and the arm decision of ONE report (MJ-8.2, Gate 2 attempt 2 C-A), compiled only under USBH_HOST_FAKE:
 *     #ifdef USBH_HOST_FAKE  extern void (*usbp_seam)(int where);  ... if (usbp_seam != 0) usbp_seam(1); #endif
 * the test DEFINES the pointer (test_usbp_glue.c); where: 1 = after the room test and the park decision, before usbh_ptr_arm_ok. */
extern void (*usbp_seam)(int where);

#endif
