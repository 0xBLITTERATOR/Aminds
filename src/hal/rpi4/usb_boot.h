/*
 * usb_boot.h - R0568 (ADR-0090 D3.1, D13.7, D14; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1
 * RATIFIED 2026-11-24; spec revision 5, 6.1, 6.12, 7): core 0's part of the USB host. Built only with AMINDS_USB_HOST.
 *   usb_boot_run       - at initialisation, once, from kernel_main after smp_rpi4_release_all() and before marker 5 (B0-B9);
 *   usb0_status_field  - at each status line, from ks_on_status after fc_status(): " usb: ..." and 6.12's triggers latched;
 *   usb0_after_status  - just after the status line's newline, from guest.c (spec 3.3 (e); his G3-F1 "a: subito dopo la riga di stato
 *                        (Recommended)"): the lost line, the disable (6.12; "> D disable" before the Command write), the log drain (7.3).
 */
#ifndef AMINDS_HAL_RPI4_USB_BOOT_H
#define AMINDS_HAL_RPI4_USB_BOOT_H

#include <stdint.h>
#include "usb_cells.h"

void usb_boot_run(void);
void usb0_status_field(void);
void usb0_after_status(void);
#ifdef AM_CORES_USB_KBD
void usb0_kb_capture(void);                          /* R0573 (KB-13.3): at the start of ks_on_status, before its first uart0_puts */
uint32_t usb0_kb_cap_rd(void);
uint32_t usb0_kb_cap_wr(void);
#endif

/* the one mailbox binding (spec 6.1, B6): defined in usb_boot.c's board branch as a call of am_fb_rpi4_probe_property, so that
 * tests/check_flip_mbox.sh M2/M3/M9 see the one caller in a .c file; returns 0 only if the transport refused */
int usb0_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out);

/* usb0_format_rec (spec 7.2) and usb0_drain are static (spec 10.3 M9 (e)); the host tests #include usb_boot.c (his G3-F3 a) */

#ifdef USBH_HOST_FAKE
/* the host tests' seams for the status line (spec 11.1, CORE 0's DISABLE harness) */
uint32_t usb0_hw_tx_room(void);
uint32_t usb0_hw_core3_fault(void);
uint32_t usb0_hw_stack_hw(void);
#endif

#endif /* AMINDS_HAL_RPI4_USB_BOOT_H */
