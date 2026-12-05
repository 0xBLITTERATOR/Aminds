/*
 * ptr_wrap.h - R0578 Gate 3: the entry-point hooks of ptr_wrap.c (the glue usb_ptr.c included unedited, its seven entry points wrapped). TPW_FLUSH is usbh_ptr_hold_poll, whose first
 * duty under AM_CORES_USB_PAD2 is the flush of the owed difference (TP-7.6 (e)).
 */
#ifndef R0578_PTR_WRAP_H
#define R0578_PTR_WRAP_H

#include <stdint.h>

enum { TPW_INIT = 0, TPW_MOUNT, TPW_UNMOUNT, TPW_REPORT, TPW_DEAD, TPW_FLUSH, TPW_TICK, TPW_N };
extern void (*tpw_enter)(int which, uint32_t ws, uint32_t pi);
extern void (*tpw_exit)(int which, uint32_t ws, uint32_t pi);

#endif
