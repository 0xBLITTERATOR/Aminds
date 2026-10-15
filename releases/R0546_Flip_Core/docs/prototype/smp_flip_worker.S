/*
 * smp_flip_worker.S - R0546 Gate 1 PROTOTYPE (non-normative). Entered from smp_idle on core 2 only, late area in x26 and stack index in x22.
 *   fw_entry   paints the stack slice above the canary, then (revision 2) reloads the descriptor's one word on every pass and polls the start flag with ldar + yield:
 *              NO exclusive instruction, NO wfe (so ADR-0081 D4 rule 7's whole-image clause and rule 8 are untouched).
 *   fw_run     the one bl: smp_flip_worker_main(shared). It returns after the stop word; the loop then polls forever (no exit).
 */
#include "smp_layout.h"
#define CTL_START_OFF 0        /* the offset of ctl.start inside the shared block is added by the C side's pointer; here: shared+FW_CTL_OFF */
#define FW_CTL_OFF    256      /* offsetof(fc_shared_t, ctl): pub@0, back@128, ctl@256, stat@384, size 512 [measured, PROTO]; Gate 3 ties it by a _Static_assert in smp_flip_ctx.c */
    .section ".text.smp_flip", "ax"
    .balign 4
    .global smp_flip_worker
smp_flip_worker:
    adrp    x0, g_smp_stack
    add     x0, x0, :lo12:g_smp_stack
    add     x0, x0, x22, lsl #SMP_STACK_SHIFT
    add     x0, x0, #8
    mov     x1, sp
    movz    x2, #(SMP_STK_PATTERN & 0xFFFF)
    movk    x2, #((SMP_STK_PATTERN >> 16) & 0xFFFF), lsl #16
    movk    x2, #((SMP_STK_PATTERN >> 32) & 0xFFFF), lsl #32
    movk    x2, #((SMP_STK_PATTERN >> 48) & 0xFFFF), lsl #48
fw_paint:
    cmp     x0, x1
    b.hs    fw_ctx
    str     x2, [x0], #8
    b       fw_paint
fw_ctx:
    adrp    x9, g_flip_ctx
    add     x9, x9, :lo12:g_flip_ctx
fw_wait:
    ldr     x19, [x9, #0]                       /* the descriptor word, RELOADED on every pass (Gate 2 C2): core 0 fills it before the release of the secondaries, */
    cbz     x19, .Lfw_pause                     /* but a zero is never dereferenced: until it is non-zero this core only yields */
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
