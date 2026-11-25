/*
 * smp_usb_ctx.c - R0568 (ADR-0090 D3.2, D6.4; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec 4.3): the one
 * definition of the USB worker's descriptor and shared block. Normal Write-Back .bss (cleared by core 0 before any release, ADR-0074
 * D7.3), coherent between the cores, no maintenance. Built only with AMINDS_USB_HOST, -fno-lto (spec 2).
 */
#include <stddef.h>
#include "smp_usb_ctx.h"

_Static_assert(offsetof(smp_usb_ctx_t, cells) == 0u, "R0568: smp_usb_worker.S loads the block's address at offset 0");
_Static_assert(offsetof(usb_cells_t, ctl) + offsetof(usb_ctl_t, start) == USB_CTL_START,
               "R0568: ctl.start is the block's first word (the assembly's ldar w0, [x19]; Gate 2 C-8)");

smp_usb_ctx_t g_usb_ctx __attribute__((aligned(128)));
usb_cells_t g_usb_cells __attribute__((aligned(128)));
