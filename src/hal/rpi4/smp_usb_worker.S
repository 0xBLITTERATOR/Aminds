/*
 * smp_usb_worker.S - R0568 (ADR-0090 D4 U1-U2, D5.2; RATIFIED by Francesco 2026-11-23, "a: ratifico (Recommended)"; spec 5.2): core
 * 3's entry in a USB-host image, reached only from smp_idle (smp_entry.S, under #ifdef AM_CORES_USB, after the core-2 branch). Built only
 * with AMINDS_USB_HOST. Its form is fixed by U2 (tests/check_usb_worker.sh): the stack painted above the canary as smp_flip_worker.S
 * does; the descriptor wait; start != 1 -> uw_idle; the event stream's set-up (EXACTLY seven instructions, U5); the loop; the idle.
 * Exactly one bl, to usbh_worker_step; wfe only at uw_loop and uw_idle; every branch target a label of this file.
 * CNTKCTL_EL1 (DDI 0487 M.d D24.10, D24.10.15): bits [7:2] := EVNTI 11, EVNTDIR 0, EVNTEN 1; bit 17 EVNTIS := 0 (Gate 2 B-1 (a)).
 */
#include "smp_layout.h"
#include "usb_cells.h"

    .section ".text.smp_usb", "ax"
    .balign 4
    .global smp_usb_worker
smp_usb_worker:
    adrp    x0, g_smp_stack
    add     x0, x0, :lo12:g_smp_stack
    add     x0, x0, x22, lsl #SMP_STACK_SHIFT   /* this core's slice; its lowest 8 bytes are the canary core 0 checks */
    add     x0, x0, #8                          /* above the canary */
    mov     x1, sp                              /* the stack top: nothing below it is live */
    movz    x2, #(SMP_STK_PATTERN & 0xFFFF)
    movk    x2, #((SMP_STK_PATTERN >> 16) & 0xFFFF), lsl #16
    movk    x2, #((SMP_STK_PATTERN >> 32) & 0xFFFF), lsl #32
    movk    x2, #((SMP_STK_PATTERN >> 48) & 0xFFFF), lsl #48   /* SMP_STK_PATTERN */
uw_paint:
    cmp     x0, x1
    b.hs    uw_ctx
    str     x2, [x0], #8
    b       uw_paint
uw_ctx:
    adrp    x9, g_usb_ctx
    add     x9, x9, :lo12:g_usb_ctx
uw_wait:
    ldr     x19, [x9]                           /* the descriptor word, reloaded on every pass */
    cbz     x19, uw_pause                       /* a zero is never dereferenced */
    ldar    w0, [x19]                           /* ctl.start, offset USB_CTL_START = 0 (acquire; Gate 2 C-8) */
    cbnz    w0, uw_go
uw_pause:
    yield
    b       uw_wait
uw_go:
    cmp     w0, #1
    b.ne    uw_idle                             /* start = 2: core 0 failed; the controller is never touched */
    mrs     x0, cntkctl_el1
    bic     x0, x0, #USB_CNTKCTL_CLR_LO
    bic     x0, x0, #USB_CNTKCTL_CLR_EVNTIS
    mov     x1, #USB_CNTKCTL_SET
    orr     x0, x0, x1
    msr     cntkctl_el1, x0
    isb
uw_loop:
    mov     x0, x19
    bl      usbh_worker_step
    cbnz    w0, uw_idle
    wfe
    b       uw_loop
uw_idle:
    wfe
    b       uw_idle
