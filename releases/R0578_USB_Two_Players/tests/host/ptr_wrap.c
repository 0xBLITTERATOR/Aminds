/*
 * ptr_wrap.c - R0578 Gate 3 (specs/usb_two_players.txt revision 4, TP-7.5's I-DIRTY and I-MOUSE: "at the EXIT of every entry point of core 3 that can write the assignment state ...
 * T-ASSIGN asserts I-DIRTY after EVERY step of EVERY scenario (a step is one entry point's exit)"). The glue src/hal/rpi4/usb_ptr.c is INCLUDED here, unedited, with its entry points
 * renamed by the preprocessor; this file defines the real names as wrappers that call the test's ENTER hook (before: the test may set the ring's free bytes exactly at that entry) and
 * EXIT hook (after: the invariants). Every other unit (usb_worker.c, usb_enum.c, ...) calls the wrappers through the unchanged names. A call from inside usb_ptr.c to one of its own
 * entry points reaches the renamed body, so a hook sees each OUTERMOST entry and exit, which is the invariants' unit.
 * Built with the test's definitions (USBH_HOST_FAKE, AM_CORES_USB_KBD/PTR/PAD/PAD2); linked INSTEAD of usb_ptr.c.
 */
#define usbh_ptr_init      tpw_real_init
#define usbh_ptr_mount     tpw_real_mount
#define usbh_ptr_unmount   tpw_real_unmount
#define usbh_ptr_report    tpw_real_report
#define usbh_ptr_dead      tpw_real_dead
#define usbh_ptr_hold_poll tpw_real_hold_poll
#define usbh_ptr_tick      tpw_real_tick
#include "usb_ptr.c"
#undef usbh_ptr_init
#undef usbh_ptr_mount
#undef usbh_ptr_unmount
#undef usbh_ptr_report
#undef usbh_ptr_dead
#undef usbh_ptr_hold_poll
#undef usbh_ptr_tick

#include "ptr_wrap.h"

void (*tpw_enter)(int which, uint32_t ws, uint32_t pi);
void (*tpw_exit)(int which, uint32_t ws, uint32_t pi);

void usbh_ptr_init(uint64_t floor_period, uint64_t stat_period);
void usbh_ptr_mount(uint32_t ws, uint32_t pi);
void usbh_ptr_unmount(uint32_t ws, uint32_t pi);
void usbh_ptr_report(uint32_t ws, uint32_t pi, uint32_t len);
void usbh_ptr_dead(void);
void usbh_ptr_hold_poll(void);
void usbh_ptr_tick(uint64_t now);

#define TPW_IN(w, a, b)  do { if (tpw_enter != 0) tpw_enter((w), (a), (b)); } while (0)
#define TPW_OUT(w, a, b) do { if (tpw_exit != 0) tpw_exit((w), (a), (b)); } while (0)

void usbh_ptr_init(uint64_t floor_period, uint64_t stat_period) { TPW_IN(TPW_INIT, 0u, 0u); tpw_real_init(floor_period, stat_period); TPW_OUT(TPW_INIT, 0u, 0u); }
void usbh_ptr_mount(uint32_t ws, uint32_t pi) { TPW_IN(TPW_MOUNT, ws, pi); tpw_real_mount(ws, pi); TPW_OUT(TPW_MOUNT, ws, pi); }
void usbh_ptr_unmount(uint32_t ws, uint32_t pi) { TPW_IN(TPW_UNMOUNT, ws, pi); tpw_real_unmount(ws, pi); TPW_OUT(TPW_UNMOUNT, ws, pi); }
void usbh_ptr_report(uint32_t ws, uint32_t pi, uint32_t len) { TPW_IN(TPW_REPORT, ws, pi); tpw_real_report(ws, pi, len); TPW_OUT(TPW_REPORT, ws, pi); }
void usbh_ptr_dead(void) { TPW_IN(TPW_DEAD, 0u, 0u); tpw_real_dead(); TPW_OUT(TPW_DEAD, 0u, 0u); }
void usbh_ptr_hold_poll(void) { TPW_IN(TPW_FLUSH, 0u, 0u); tpw_real_hold_poll(); TPW_OUT(TPW_FLUSH, 0u, 0u); }
void usbh_ptr_tick(uint64_t now) { TPW_IN(TPW_TICK, 0u, 0u); tpw_real_tick(now); TPW_OUT(TPW_TICK, 0u, 0u); }
