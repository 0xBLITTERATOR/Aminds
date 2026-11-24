/*
 * usb_probe.h - R0567 (ADR-0089 D1, D6.4; RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"): the USB board
 * probe's one entry point. Built only with AMINDS_USB_PROBE; main.c includes this header and calls usb_probe_run once, from
 * kernel_main, after smp_rpi4_release_all() and before marker 5, both under #ifdef AM_USB_PROBE (spec 6.0; tests/check_flip_mbox.sh
 * M9 (c), (d)).
 */
#ifndef AMINDS_HAL_RPI4_USB_PROBE_H
#define AMINDS_HAL_RPI4_USB_PROBE_H

/* S0-S13 (spec 6) on core 0, every result printed as [USBP] lines (spec 7); returns in every case except a synchronous abort, which
 * halts through core 0's FATAL path; leaves no state the rest of the boot reads */
void usb_probe_run(void);

#endif /* AMINDS_HAL_RPI4_USB_PROBE_H */
