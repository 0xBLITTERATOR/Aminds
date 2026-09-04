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
 * R0374 adds exactly one thing to R0123's version: settling the
 * exception level. Everything else about the target execution
 * environment - translation tables, memory attributes, MMU and caches -
 * is built in C, in mmu.c, because it is far more legible there and
 * because assembly buys nothing once .bss is clear and a stack exists.
 *
 * See releases/R0374_Target_Configuration/specs/execution_environment.md.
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
    /*
     * The exception level the firmware entered at is a FACT TO
     * ESTABLISH, not to assume (campaign brief Sec 3.1). Read it,
     * remember it in a callee-saved register so C can report it, and
     * settle deliberately at EL1 - which is where SCTLR_EL1, TTBR0_EL1,
     * MAIR_EL1 and TCR_EL1 all live, and therefore where the machine
     * runs.
     */
    mrs     x19, CurrentEL
    lsr     x19, x19, #2            /* x19 = entry EL, preserved to C */

    cmp     x19, #2
    b.ne    at_el1                  /* already EL1: nothing to drop */

    /* --- EL2 -> EL1 --------------------------------------------- */

    /* EL1 executes AArch64. */
    mrs     x0, hcr_el2
    orr     x0, x0, #(1 << 31)      /* HCR_EL2.RW */
    msr     hcr_el2, x0

    /* Let EL1 read the generic timer, and zero the virtual offset, so
     * R0377's CNTPCT_EL0 measurement is possible at all. Doing it here
     * is not anticipation: it cannot be done later, because EL2 is
     * unreachable once we have dropped. */
    mrs     x0, cnthctl_el2
    orr     x0, x0, #3              /* EL1PCTEN | EL1PCEN */
    msr     cnthctl_el2, x0
    msr     cntvoff_el2, xzr

#ifdef AM_RESEARCH_PMU
    /* research/RealTime_Fidelity_Recovery ONLY (never in a release
     * image): let EL1 use the PMU. MDCR_EL2.TPM (bit 6) and TPMCR
     * (bit 5) clear so PMU register accesses from EL1 are not trapped,
     * and HPMN (bits 4:0) = PMCR_EL0.N so every event counter belongs
     * to EL1 rather than being reserved for EL2 (Arm ARM DDI 0487,
     * MDCR_EL2 description). Done here because EL2 is unreachable once
     * we have dropped, exactly as CNTHCTL_EL2 above. */
    mrs     x0, pmcr_el0
    lsr     x0, x0, #11
    and     x0, x0, #0x1F           /* x0 = PMCR_EL0.N */
    mrs     x1, mdcr_el2
    bic     x1, x1, #(1 << 6)       /* TPM */
    bic     x1, x1, #(1 << 5)       /* TPMCR */
    bic     x1, x1, #0x1F           /* HPMN field */
    orr     x1, x1, x0              /* HPMN = N */
    msr     mdcr_el2, x1
#endif

    /* Enter EL1 with a KNOWN SCTLR_EL1: MMU, caches and alignment
     * checking all off, RES1 bits set. mmu.c turns them on
     * deliberately and in order; nothing is inherited from firmware. */
    ldr     x0, =0x30D00800
    msr     sctlr_el1, x0

    /* EL1h (SP_EL1), all of DAIF masked. */
    mov     x0, #0x3C5
    msr     spsr_el2, x0
    adr     x0, at_el1
    msr     elr_el2, x0
    eret

at_el1:
#ifdef AM_RESEARCH_BOOTMARK
    /* research/RealTime_Fidelity_Recovery session 2 ONLY: the boot
     * marker. Four build-reserve images produced no output in session
     * 1; this lights the ACT LED (GPIO 42 on the Raspberry Pi 4 - VERIFY
     * on the board) from assembly, before any C code, so a dark LED
     * means the image never reached _start and a lit LED with no UART
     * text means C entry or uart0_init is where it stops. GPFSEL4 at
     * 0xFE200010, bits 8:6 = 001 (output); GPSET1 at 0xFE200020, bit 10.
     * kernel_main turns it OFF again right after uart0_init returns. */
    ldr     x0, =0xFE200010
    ldr     w1, [x0]
    and     w1, w1, #~(7 << 6)
    orr     w1, w1, #(1 << 6)
    str     w1, [x0]
    ldr     x0, =0xFE200020
    mov     w1, #(1 << 10)
    str     w1, [x0]
#endif
    ldr     x0, =_stack_top
    mov     sp, x0

    /*
     * Zero .bss in assembly, not C: no C static/global variable can be
     * trusted to hold its initialized value until this loop has run,
     * so no C function may run before it.
     *
     * R0374 note: link.ld now aligns __bss_end to 8, so this loop can
     * neither overrun nor under-clear. Before that alignment it could
     * overrun by up to 7 bytes into the unused deep end of the stack -
     * harmless, but harmless by accident. At 1.375 MiB of .bss the
     * distinction stopped being theoretical.
     */
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
bss_clear_loop:
    cmp     x0, x1
    b.ge    bss_clear_done
    str     xzr, [x0], #8
    b       bss_clear_loop
bss_clear_done:

    /* kernel_main(entry_exception_level) */
    mov     x0, x19
    bl      kernel_main

    /* kernel_main() never returns; guard anyway. */
hang:
    wfe
    b       hang
