/*
 * flip_diag_pace.c - R0546 GATE 4 FINDING B1-HANG, OPTION A, KERNEL D6 (Francesco, 2026-10-17: "a"; flip_diag_pace.h holds the design and the
 * numbers). A DIAGNOSTIC kernel only, never a product: compiled only by -DAMINDS_FLIP_DIAG=D6, WITHOUT LTO (CMakeLists.txt), so that main.c's
 * code changes by four one-instruction call sites and nothing else; nothing is judged on it (releases/R0546_Flip_Core/docs/gate4_diag3_kernels.md).
 * No data object (no .data, .bss or .rodata: the build checks the object's sections). This object is the last of the link, so its .text lands
 * after every other unit's .text and before smp_entry.S's .text.smp, in the gap before the 2,048-aligned vectors: nothing after them moves.
 */
#include <stdint.h>
#include "flip_diag_pace.h"
#include "uart0.h"

/* the four entries: x17 = the site, x16 = the field (from the call site); every general register but x17 and x30 is saved around the C call */
__asm__(
    "    .text\n"
    "    .balign 4\n"
    "    .global am_fdp_0\n"
    "am_fdp_0:\n"
    "    mov  x17, #0\n"
    "    b    1f\n"
    "    .global am_fdp_1\n"
    "am_fdp_1:\n"
    "    mov  x17, #1\n"
    "    b    1f\n"
    "    .global am_fdp_2\n"
    "am_fdp_2:\n"
    "    mov  x17, #2\n"
    "    b    1f\n"
    "    .global am_fdp_3\n"
    "am_fdp_3:\n"
    "    mov  x17, #3\n"
    "1:  stp  x29, x30, [sp, #-176]!\n"
    "    mov  x29, sp\n"
    "    stp  x0, x1, [sp, #16]\n"
    "    stp  x2, x3, [sp, #32]\n"
    "    stp  x4, x5, [sp, #48]\n"
    "    stp  x6, x7, [sp, #64]\n"
    "    stp  x8, x9, [sp, #80]\n"
    "    stp  x10, x11, [sp, #96]\n"
    "    stp  x12, x13, [sp, #112]\n"
    "    stp  x14, x15, [sp, #128]\n"
    "    stp  x16, x18, [sp, #144]\n"
    "    mov  x0, x17\n"
    "    mov  x1, x16\n"
    "    bl   am_fdp_pace\n"
    "    ldp  x16, x18, [sp, #144]\n"
    "    ldp  x14, x15, [sp, #128]\n"
    "    ldp  x12, x13, [sp, #112]\n"
    "    ldp  x10, x11, [sp, #96]\n"
    "    ldp  x8, x9, [sp, #80]\n"
    "    ldp  x6, x7, [sp, #64]\n"
    "    ldp  x4, x5, [sp, #48]\n"
    "    ldp  x2, x3, [sp, #32]\n"
    "    ldp  x0, x1, [sp, #16]\n"
    "    ldp  x29, x30, [sp], #176\n"
    "    ret\n");

/* a busy-wait of `us` microseconds of the counter */
static void fdp_busy(uint32_t us)
{
    uint64_t freq, t0, t;

    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(freq));
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t0) :: "memory");
    do {
        __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t) :: "memory");
    } while (t - t0 < (freq / 1000000u) * (uint64_t)us);
}

void am_fdp_pace(uint64_t site, uint64_t field)
{
    if (field < FDP_FROM) {
        return;
    }
    if (site == 0u) {                      /* the marker */
        if (field == FDP_FROM) {
            fdp_busy(FDP_S_US);
        }
        uart0_tx_flush();
        return;
    }
    if (field % 10u == 0u) {               /* the governor, a tenth field */
        fdp_busy(site == 1u ? FDP_F_US : site == 2u ? FDP_P_US : FDP_G_US);
    } else if (site == 3u) {               /* the governor, after fc_field, any other field */
        fdp_busy(FDP_G2_US);
    }
}
