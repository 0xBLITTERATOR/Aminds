/*
 * smp_usb_ctx.h - R0568 (ADR-0090 D3.2, D6.4; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec 1, 3.3 (b), 4.3):
 * the USB worker's descriptor and its shared block. Built only with AMINDS_USB_HOST. The descriptor takes smp_flip_ctx.h's form for
 * g_flip_ctx (spec 3.3 (b): "Gate 3 copies that form"): one 8-byte word, the block's address, filled by core 0 IMMEDIATELY before
 * smp_rpi4_release_all by an address-of expression only (ADR-0081 D2.4's rule); core 3's smp_usb_worker.S reloads it in its wait.
 */
#ifndef AMINDS_HAL_RPI4_SMP_USB_CTX_H
#define AMINDS_HAL_RPI4_SMP_USB_CTX_H

#include <stdint.h>
#include "usb_cells.h"

typedef struct smp_usb_ctx {
    uint64_t cells;    /* offset 0: &g_usb_cells (smp_usb_worker.S: ldr x19, [x9]) */
} smp_usb_ctx_t;

extern smp_usb_ctx_t g_usb_ctx;        /* 128-aligned (smp_usb_ctx.c): its own line, written by core 0 once, before the release */
extern usb_cells_t g_usb_cells;        /* 128-aligned: the four cells (usb_cells.h) */

#endif /* AMINDS_HAL_RPI4_SMP_USB_CTX_H */
