/*
 * smp_den_worker.S - R0542 (ADR-0081 D2, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; ADR-0080
 * D12 as amended): THE CORES WORKER'S LOOP ON CORE 1. Only in images built with AMINDS_SMP_CORES; entered from smp_idle (smp_entry.S) on
 * core 1 alone, with the late area in x26 and the stack index in x22 (both set by smp_entry.S and never changed after the join).
 *
 *   smp_den_worker  paints this core's own 16 KiB stack slice above its canary with SMP_STK_PATTERN (ADR-0081 D2.5: a core-1 store to core
 *                   1's stack, invariant I6 intact; core 0 reads the high-water mark at the status print), then loads the descriptor
 *                   g_den_ctx once: x19 = &pub (the monitored word), x28 = &replayed_serial, x20 = the cores pointer.
 *   dw_loop         the monitor protocol (ADR-0080 D12.1, amended by ADR-0081 D2.3): replayed_serial is loaded first (ldar), pub is the
 *                   load that arms the monitor (ldaxr), and THAT register is compared - `b.hi`, not `b.ne`: in an S field of a K image pub
 *                   is stale while core 0's inline replays advance replayed_serial, and `b.ne` would never sleep. A stale replayed_serial
 *                   is lower, so a stale compare can only call the C function once more, never skip work. After wfe the late area's
 *                   SMP_L_WAKES counts the wake (one load, add, store).
 *   dw_run          the one bl: smp_den_worker_main(cores), the one C function this assembly reaches (ADR-0079 W2), in the wrapper unit
 *                   the image's options select (neutral, forced-wait, K). x19-x28 are callee-saved across it.
 *
 * tests/check_den_worker.sh rule 8 pins this form on the linked ELF; it is the only wfe of the cores worker (W9 rule 2). Comments are C
 * block comments only (tests/check_pmu_confinement.sh strips the two C comment forms and nothing else). No exit: the loop runs to power-off.
 */
#include "smp_layout.h"

    .section ".text.smp_den", "ax"
    .balign 4
    .global smp_den_worker
smp_den_worker:
    adrp    x0, g_smp_stack
    add     x0, x0, :lo12:g_smp_stack
    add     x0, x0, x22, lsl #SMP_STACK_SHIFT   /* this core's slice; its lowest 8 bytes are the canary core 0 checks */
    add     x0, x0, #8                          /* above the canary */
    mov     x1, sp                              /* the stack top: nothing below it is live */
    movz    x2, #(SMP_STK_PATTERN & 0xFFFF)
    movk    x2, #((SMP_STK_PATTERN >> 16) & 0xFFFF), lsl #16
    movk    x2, #((SMP_STK_PATTERN >> 32) & 0xFFFF), lsl #32
    movk    x2, #((SMP_STK_PATTERN >> 48) & 0xFFFF), lsl #48   /* SMP_STK_PATTERN */
dw_paint:
    cmp     x0, x1
    b.hs    dw_ctx
    str     x2, [x0], #8
    b       dw_paint
dw_ctx:
    adrp    x9, g_den_ctx
    add     x9, x9, :lo12:g_den_ctx
    ldr     x19, [x9, #CTX_PUB]
    ldr     x28, [x9, #CTX_REPL]
    ldr     x20, [x9, #CTX_CORES]
dw_loop:
    ldar    x2, [x28]                           /* replayed_serial, first */
    ldaxr   x1, [x19]                           /* pub: arms the monitor on the word core 0 stores */
    cmp     x1, x2
    b.hi    dw_run                              /* pub > replayed_serial: a record to replay */
    wfe
    ldr     x0, [x26, #SMP_L_WAKES]
    add     x0, x0, #1
    str     x0, [x26, #SMP_L_WAKES]
    b       dw_loop
dw_run:
    mov     x0, x20
    bl      smp_den_worker_main
    b       dw_loop
