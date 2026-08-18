/*
 * boot.S -- AArch64 entry point for the Raspberry Pi 4 Model B
 * (BCM2711) reference platform.
 *
 * The Pi 4 firmware, with arm_64bit=1 in config.txt, loads kernel8.img
 * at physical address 0x80000 and starts core 0 there directly. Cores
 * 1-3 are independently re-checked and parked here via MPIDR_EL1
 * rather than relying on the firmware's own undocumented spin-table
 * parking behavior (Manifest Sec 4.6, "No Magic") - this code is
 * correct standalone regardless of what the firmware does before it
 * gets control.
 *
 * See releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md.
 */

.section ".text.boot"

.global _start
_start:
    mrs     x0, mpidr_el1
    and     x0, x0, #3
    cbz     x0, primary_core

park_loop:
    wfe
    b       park_loop

primary_core:
    ldr     x0, =_stack_top
    mov     sp, x0

    /*
     * Zero .bss in assembly, not C: no C static/global variable can be
     * trusted to hold its initialized value until this loop has run,
     * so no C function may run before it.
     */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
bss_clear_loop:
    cmp     x0, x1
    b.ge    bss_clear_done
    str     xzr, [x0], #8
    b       bss_clear_loop
bss_clear_done:

    bl      kernel_main

    /* kernel_main() never returns in this Release; guard anyway. */
hang:
    wfe
    b       hang
