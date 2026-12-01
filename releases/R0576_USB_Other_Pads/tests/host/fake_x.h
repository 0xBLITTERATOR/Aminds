/*
 * fake_x.h - R0576 Gate 3: R0574's fake (fake_p.h, NOT edited: releases/R0574_USB_Mouse_Joystick/tests/host) plus ONE device kind, DK_XPAD, served by R0576's fake_dev_x.c.
 * A DK_XPAD device has 1-3 HID interfaces; each interface's class triple, report descriptor (TYPED bytes), endpoint size, report-descriptor STALL and "leaves the bus at this request"
 * are the test's table fx[], indexed like the scenario's devices (sc.dev[i] <-> fx[i]). Its endpoints are 0x81, 0x82, 0x83 (fk_report's ep 1..3).
 */
#ifndef R0576_FAKE_X_H
#define R0576_FAKE_X_H

#include "fake_p.h"

#define DK_XPAD 30                  /* R0576: below rd_req[32] of the copied model */

typedef struct {
    uint8_t cls[3];                 /* the interface's class triple (cls[0] is 3, HID) */
    const uint8_t *desc;            /* its report descriptor, typed bytes */
    int len;
    int mps;                        /* its interrupt IN's wMaxPacketSize */
    int rd_stall;                   /* its GET_DESCRIPTOR(HID report) STALLs */
    int drop_at_rd;                 /* the device leaves the bus 2 ms after this interface's report-descriptor request, unanswered */
} fx_if_t;

typedef struct {
    uint16_t vid, pid;
    int nif;
    fx_if_t ifs[3];
} fx_dev_t;

extern fx_dev_t fx[FU_MAXDEV];

#endif
