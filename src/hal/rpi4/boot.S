/*
 * boot.S -- AArch64 entry point for the Raspberry Pi 4 Model B
 * (BCM2711) reference platform.
 *
 * The Pi 4 firmware, with arm_64bit=1 in config.txt, loads kernel8.img
 * at physical address 0x80000 and starts core 0 there directly. Any
 * core that reaches _start with a non-zero core number (MPIDR_EL1 & 3)
 * is independently re-checked and parked here (Manifest Sec 4.6, "No
 * Magic"), so this code is correct standalone regardless of what the
 * firmware does before it gets control. That is all the loop below
 * does. On this firmware cores 1-3 are parked in its own spin table
 * (ADR-0073 S3, hypothesis-grade) and are not expected to reach _start
 * at all. In AMINDS_SMP images (the default since R0539, ADR-0078 D1)
 * core 0 releases them from that spin table once the MMU is on
 * (smp_rpi4.c; ADR-0074 D2; observed on the board by R0535) and they
 * run smp_entry.S, not this file; with AMINDS_SMP=OFF they stay in the
 * stub.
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

#ifdef AMINDS_SUBSTRATE_PROBE
    /* R0534: the read-only substrate probe runs here, at the exception
     * level the firmware left, BEFORE the first write at EL2 (HCR_EL2
     * below) and before the drop that makes EL2 unreachable. C needs a
     * stack and a cleared .bss (no C function may run before it); at_el1
     * clears again, so kernel_main sees the state it sees today. x19
     * survives the call. */
    ldr     x0, =_stack_top
    mov     sp, x0
    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
sp_bss_clear_loop:
    cmp     x0, x1
    b.ge    sp_bss_clear_done
    str     xzr, [x0], #8
    b       sp_bss_clear_loop
sp_bss_clear_done:
    mov     x0, x19
    bl      substrate_probe
#endif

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

    /* EVERY build (R0460, ADR-0057 D2.5, RATIFIED by Francesco
     * 2026-09-12, amending ADR-0008): make sure EL2 does not trap EL1's
     * PMU register accesses - MDCR_EL2.TPMCR (bit 5) and TPM (bit 6).
     * Their reset value is 0, but the firmware's leaving them so is a
     * fact to establish, not assume, and a trap here would hang with no
     * output. Like cnthctl_el2 above, it can only be done before the
     * drop.
     *   Until R0460 this was inside #ifdef AM_ENGINE_PROFILE, because
     * only the research image read the counters. R0460's measurement
     * instrument ships in every image - the image's own layout is what
     * it measures, so a measurement build whose layout differs from the
     * shipped one would measure the wrong thing - and the clear ships
     * with it. */
    mrs     x0, mdcr_el2
    bic     x0, x0, #(3 << 5)
    msr     mdcr_el2, x0

#ifdef AMINDS_SMP
    /* R0539 (ADR-0078 D3, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a;
     * C8 ramo"; R-SMP-FP0, ADR-0074 A-Q3 (a)): core 0's FP/SIMD enable, the
     * same two controls smp_entry.S steps 11-12 write on cores 1-3.
     * CPTR_EL2.TFP is EL2's and EL2 is unreachable after the drop;
     * CPACR_EL1.FPEN is written here too, at EL2, because an EL1 write
     * would trap to EL2 if CPTR_EL2.TCPAC were set (ADR-0074 D5.2). Both
     * reset UNKNOWN. Read-modify-write, so the bits the firmware left stay
     * as they are. The isb makes both effective before the eret;
     * smp_rpi4_core0_vectors() proves it at EL1 with an fpcr read. Only in
     * AMINDS_SMP images: with the option OFF this block does not exist and
     * the image is the pre-flip one. */
    mrs     x0, cptr_el2
    bic     x0, x0, #(1 << 10)      /* TFP */
    msr     cptr_el2, x0
    mrs     x0, cpacr_el1
    orr     x0, x0, #(3 << 20)      /* FPEN = 0b11 */
    msr     cpacr_el1, x0
    isb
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
