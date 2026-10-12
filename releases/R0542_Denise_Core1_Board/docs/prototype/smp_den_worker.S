/* PROTOTYPE (R0542 Gate 1, scratch only): ADR-0081 D3's loop. The descriptor g_den_ctx is read once; g_machine stays static. */
#include "smp_layout.h"
    .section ".text.smp_den", "ax"
    .balign 4
    .global smp_den_worker
smp_den_worker:
    adrp    x9, g_den_ctx
    add     x9, x9, :lo12:g_den_ctx
    ldr     x19, [x9, #CTX_PUB]
    ldr     x28, [x9, #CTX_REPL]
    ldr     x20, [x9, #CTX_CORES]
dw_loop:
    ldar    x2, [x28]
    ldaxr   x1, [x19]
    cmp     x1, x2
    b.hi    dw_run
    wfe
    ldr     x0, [x26, #SMP_L_WAKES]
    add     x0, x0, #1
    str     x0, [x26, #SMP_L_WAKES]
    b       dw_loop
dw_run:
    mov     x0, x20
    bl      smp_den_worker_main
    b       dw_loop
