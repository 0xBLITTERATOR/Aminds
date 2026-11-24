/*
 * usb_boot.h - R0568 (ADR-0090 D3.1, D13.7, D14; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; Amendment A1
 * RATIFIED 2026-11-24; spec revision 5, 6.1, 6.12, 7): core 0's part of the USB host. Built only with AMINDS_USB_HOST.
 *   usb_boot_run       - at initialisation, once, from kernel_main after smp_rpi4_release_all() and before marker 5 (B0-B9);
 *   usb0_status_field  - at each status line, from ks_on_status after fc_status(): " usb: ...", the log drain, the disable (6.12).
 */
#ifndef AMINDS_HAL_RPI4_USB_BOOT_H
#define AMINDS_HAL_RPI4_USB_BOOT_H

#include <stdint.h>
#include "usb_cells.h"

void usb_boot_run(void);
void usb0_status_field(void);
/* the log drain of spec 7.3 and the lines usb0_status_field queued (the lost, disable and pending lines): its call site, AFTER the
 * status line's newline, is an OPEN ITEM for Francesco (releases/R0568_USB_Enumeration/docs/gate3_record.txt, finding G3-F1) */
void usb0_drain(void);

/* the one mailbox binding (spec 6.1, B6): defined in usb_boot.c's board branch as a call of am_fb_rpi4_probe_property, so that
 * tests/check_flip_mbox.sh M2/M3/M9 see the one caller in a .c file; returns 0 only if the transport refused */
int usb0_prop(uint32_t tag, uint32_t req_word, uint32_t value_in, uint32_t *code, uint32_t *tag_word, uint32_t *value_out);

/* the record formatter of spec 7.2 (also the host tests' formatter: T-ENUM's golden transcripts are its output) */
uint32_t usb0_format_rec(const usb_rec_t *r, char *out, uint32_t cap);

#ifdef USBH_HOST_FAKE
/* the host tests' seams for the status line (spec 11.1, CORE 0's DISABLE harness) */
uint32_t usb0_hw_tx_room(void);
uint32_t usb0_hw_core3_fault(void);
uint32_t usb0_hw_stack_hw(void);
#endif

#endif /* AMINDS_HAL_RPI4_USB_BOOT_H */
