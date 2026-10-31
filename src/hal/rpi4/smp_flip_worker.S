/*
 * smp_flip_worker.S - R0546 (ADR-0084 D1.2, D2 F8, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
 * specs/flip_core.md 4.1): THE FLIP WORKER'S ENTRY ON CORE 2. Only in images built with AMINDS_FLIP_CORE; entered from smp_idle (smp_entry.S) on
 * core 2 alone, with the late area in x26 and the stack index in x22 (both set by smp_entry.S and never changed after the join).
 *
 *   smp_flip_worker  paints this core's own 16 KiB stack slice above its canary with SMP_STK_PATTERN (as smp_den_worker.S does; core 0 reads the
 *                    high-water mark at the status print, `fstkhw`), then takes the descriptor's address.
 *   fw_wait          RELOADS the descriptor's one word on every pass and never dereferences zero; when it is non-zero, polls ctl.start with an
 *                    acquire load (ldar) and yields: no exclusive instruction and no wfe, so ADR-0081 D4's whole-image rules 7 and 8 are untouched.
 *   fw_run           the one bl: smp_flip_worker_main(shared). It returns after ctl.stop (having stored stat.ack); fw_idle then yields for ever.
 *
 * tests/check_flip_worker.sh rule F8 pins this form on the linked ELF (exactly one bl; no wfe; fw_wait is ldr; cbz; add; ldar; cbnz; yield; b).
 * Comments are C block comments only. No exit.
 */
#include "smp_layout.h"

    .section ".text.smp_flip", "ax"
    .balign 4
    .global smp_flip_worker
smp_flip_worker:
    adrp    x0, g_smp_stack
    add     x0, x0, :lo12:g_smp_stack
    add     x0, x0, x22, lsl #SMP_STACK_SHIFT   /* this core's slice; its lowest 8 bytes are the canary core 0 checks */
    add     x0, x0, #8                          /* above the canary */
    mov     x1, sp                              /* the stack top: nothing below it is live */
    movz    x2, #(SMP_STK_PATTERN & 0xFFFF)
    movk    x2, #((SMP_STK_PATTERN >> 16) & 0xFFFF), lsl #16
    movk    x2, #((SMP_STK_PATTERN >> 32) & 0xFFFF), lsl #32
    movk    x2, #((SMP_STK_PATTERN >> 48) & 0xFFFF), lsl #48   /* SMP_STK_PATTERN */
fw_paint:
    cmp     x0, x1
    b.hs    fw_ctx
    str     x2, [x0], #8
    b       fw_paint
fw_ctx:
    adrp    x9, g_flip_ctx
    add     x9, x9, :lo12:g_flip_ctx
fw_wait:
    ldr     x19, [x9, #FCTX_SHARED]             /* the descriptor word, RELOADED on every pass (core 0 fills it before the release) */
    cbz     x19, .Lfw_pause                     /* a zero is never dereferenced: until it is non-zero this core only yields */
    add     x2, x19, #FW_CTL_OFF                /* &ctl.start */
    ldar    x1, [x2]                            /* ctl.start (acquire) */
    cbnz    x1, fw_run
.Lfw_pause:
    yield
    b       fw_wait
fw_run:
    mov     x0, x19
    bl      smp_flip_worker_main
fw_idle:
    yield
    b       fw_idle
