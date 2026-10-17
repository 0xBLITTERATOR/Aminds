/*
 * smp_entry.S -- R0535 (ADR-0074, specs/secondary_release.md 2.3). Only with AMINDS_SMP=ON.
 *
 * The secondaries' entire code, from the firmware's spin table to the idle loop: their own EL2
 * configuration (ADR-0074 D3), the drop to EL1, the FP/SIMD proof (D5), the join to core 0's
 * translation tables (D4), the stack proof and the idle loop (D8); the two vector tables and their
 * fault handlers (D6, fault policy (a)); and core 0's fault trampoline (D6.5, Q2).
 *
 * Normative listing: specs/secondary_release.md 2.4. Gate 3 may add comments, labels and blank lines;
 * it renames nothing a check names and changes no order, base register or value
 * (tests/check_smp_release.sh R4, R6, R6b, R9-R15, R19, R21, R22, R26-R28).
 *
 * Comments are C block comments ONLY: tests/check_pmu_confinement.sh strips the two C comment forms
 * and nothing else, so a hash or at-sign comment would be read there as code.
 *
 * Assembly only, entry to idle: no call, no C, on a secondary (D8.1). The secondary prints nothing,
 * signals nothing and touches no shared state but its own record and stack (invariant I6).
 */
#include "smp_layout.h"

    .section ".text.smp", "ax"
    .balign 4

/* the early area's step marker: a Device store, MMU off, base x20 */
    .macro STEP_E k
    mov     x0, #\k
    str     x0, [x20, #SMP_E_STEP]
    .endm

    .global smp_secondary_entry
smp_secondary_entry:
    mov     x23, x0                          /* x0 at entry, recorded at step 2 */
    mrs     x21, mpidr_el1
    and     x21, x21, #0xff                  /* n = Aff0 */
    sub     x22, x21, #1                     /* record / stack index */
    cmp     x22, #SMP_NSEC
    b.hs    smp_park                         /* not core 1..3: no record to write */
    adrp    x20, g_smp_rec
    add     x20, x20, :lo12:g_smp_rec
    add     x20, x20, x22, lsl #SMP_REC_SHIFT   /* x20 = this core's record = its early area */

    STEP_E  1
    adrp    x0, smp_vectors_el2
    add     x0, x0, :lo12:smp_vectors_el2    /* 2 KiB aligned: bits [10:0] of the sum are zero */
    msr     vbar_el2, x0
    isb

    STEP_E  2
    str     x23, [x20, #SMP_E_ENTRY_X0]
    mrs     x0, CurrentEL
    str     x0, [x20, #SMP_E_CUREL]
    mrs     x0, midr_el1
    str     x0, [x20, #SMP_E_MIDR]
    mrs     x0, mpidr_el1
    str     x0, [x20, #SMP_E_MPIDR]
    mrs     x0, sctlr_el2
    str     x0, [x20, #SMP_E_SCTLR_EL2]
    mrs     x0, hcr_el2
    str     x0, [x20, #SMP_E_HCR_EL2]
    mrs     x0, actlr_el2
    str     x0, [x20, #SMP_E_ACTLR_EL2]
    mrs     x0, daif
    str     x0, [x20, #SMP_E_DAIF]
    mrs     x0, cntfrq_el0
    str     x0, [x20, #SMP_E_CNTFRQ]
    mrs     x0, cnthctl_el2
    str     x0, [x20, #SMP_E_CNTHCTL_EL2]
    mrs     x0, mdcr_el2
    str     x0, [x20, #SMP_E_MDCR_EL2]
    mrs     x0, cntkctl_el1
    str     x0, [x20, #SMP_E_CNTKCTL_EL1]

    STEP_E  3
    mrs     x0, s3_1_c15_c2_0                /* CPUACTLR_EL1 */
    str     x0, [x20, #SMP_E_CPUACTLR]
    STEP_E  4
    mrs     x24, s3_1_c15_c2_1               /* CPUECTLR_EL1, as found */
    str     x24, [x20, #SMP_E_CPUECTLR0]
    STEP_E  5
    mrs     x0, cptr_el2
    str     x0, [x20, #SMP_E_CPTR_EL2]
    STEP_E  6
    mrs     x0, cpacr_el1
    str     x0, [x20, #SMP_E_CPACR_EL1]

    STEP_E  7                                /* SMPEN: only if clear, that one bit */
    tbnz    x24, #6, 1f
    orr     x24, x24, #0x40
    msr     s3_1_c15_c2_1, x24
    isb
1:  mrs     x0, s3_1_c15_c2_1
    str     x0, [x20, #SMP_E_CPUECTLR1]

    STEP_E  8                                /* HCR_EL2 written whole: RW alone */
    mov     x0, #0x80000000
    msr     hcr_el2, x0
    isb

    STEP_E  9                                /* generic timer: EL1 counter access, no event streams */
    mrs     x0, cnthctl_el2
    orr     x0, x0, #3                       /* EL1PCTEN | EL1PCEN */
    bic     x0, x0, #4                       /* EVNTEN */
    msr     cnthctl_el2, x0
    msr     cntvoff_el2, xzr
    mrs     x0, cntkctl_el1
    bic     x0, x0, #4                       /* EVNTEN */
    msr     cntkctl_el1, x0

    STEP_E  10                               /* ADR-0057 D2.5's clear, on this core */
    mrs     x0, mdcr_el2
    bic     x0, x0, #(3 << 5)                /* TPMCR | TPM */
    msr     mdcr_el2, x0

    STEP_E  11                               /* CPTR_EL2.TFP cleared */
    mrs     x0, cptr_el2
    bic     x0, x0, #(1 << 10)
    msr     cptr_el2, x0
    isb
    mrs     x0, cptr_el2
    str     x0, [x20, #SMP_E_CPTR_AFTER]

    STEP_E  12                               /* CPACR_EL1.FPEN = 0b11, written at EL2 (ADR-0074 D5.2) */
    mrs     x0, cpacr_el1
    orr     x0, x0, #(3 << 20)
    msr     cpacr_el1, x0
    isb
    mrs     x0, cpacr_el1
    str     x0, [x20, #SMP_E_CPACR_AFTER]

    STEP_E  13                               /* EL1's view: a known SCTLR_EL1, vectors, a stack */
    movz    x0, #(SMP_SCTLR_EL1_INIT & 0xFFFF)
    movk    x0, #(SMP_SCTLR_EL1_INIT >> 16), lsl #16   /* the macro, tied to boot.S by R26 */
    msr     sctlr_el1, x0
    adrp    x0, smp_vectors_el1
    add     x0, x0, :lo12:smp_vectors_el1
    msr     vbar_el1, x0
    adrp    x0, g_smp_stack
    add     x0, x0, :lo12:g_smp_stack
    add     x0, x0, x22, lsl #SMP_STACK_SHIFT
    add     x0, x0, #SMP_STACK_SIZE          /* this core's stack top, 16-byte aligned */
    msr     sp_el1, x0

    STEP_E  14
    mov     x0, #SMP_SPSR_EL1H
    msr     spsr_el2, x0
    adr     x0, smp_at_el1
    msr     elr_el2, x0
    eret

smp_at_el1:                                  /* EL1h, MMU and caches off, DAIF masked */
    STEP_E  15
    mrs     x25, fpcr                        /* the on-silicon proof of D5 */

    STEP_E  16
    adrp    x0, g_smp_param
    add     x0, x0, :lo12:g_smp_param
    ldr     x1, [x0, #SMP_P_MAIR]            /* core 0's live registers, cleaned by core 0 */
    ldr     x2, [x0, #SMP_P_TCR]
    ldr     x3, [x0, #SMP_P_TTBR0]

    STEP_E  17
    msr     mair_el1, x1
    msr     tcr_el1, x2
    msr     ttbr0_el1, x3
    isb
    tlbi    vmalle1
    ic      iallu
    dsb     nsh
    isb

    STEP_E  18                               /* the LAST store to the early area */
    mrs     x0, sctlr_el1
    mov     x1, #SMP_SCTLR_MCI
    orr     x0, x0, x1
    msr     sctlr_el1, x0
    isb
smp_joined:                                  /* MMU and caches on: the late area, base x26, from here */
    add     x26, x20, #SMP_LATE_OFF

    mov     x0, #19
    str     x0, [x26, #SMP_L_STEP]
    mrs     x0, cntpct_el0
    str     x0, [x26, #SMP_L_ARRIVAL]
    str     x25, [x26, #SMP_L_FPCR]
    mov     x0, #1
    str     x0, [x26, #SMP_L_FP_OK]
    mrs     x0, sctlr_el1
    str     x0, [x26, #SMP_L_SCTLR_EL1]
    mrs     x0, ttbr0_el1
    str     x0, [x26, #SMP_L_TTBR0]

    mov     x0, #20
    str     x0, [x26, #SMP_L_STEP]
    mov     x1, sp
    str     x1, [x26, #SMP_L_SP]
    movz    x2, #(SMP_STK_PATTERN & 0xFFFF)
    movk    x2, #((SMP_STK_PATTERN >> 16) & 0xFFFF), lsl #16
    movk    x2, #((SMP_STK_PATTERN >> 32) & 0xFFFF), lsl #32
    movk    x2, #((SMP_STK_PATTERN >> 48) & 0xFFFF), lsl #48   /* SMP_STK_PATTERN */
    stp     x2, x2, [sp, #-16]!
    ldp     x3, x4, [sp], #16
    cmp     x3, x2
    ccmp    x4, x2, #0, eq
    cset    x5, eq
    str     x5, [x26, #SMP_L_STK_OK]

    mov     x0, #21
    str     x0, [x26, #SMP_L_STEP]
    dsb     sy                               /* the fields above before the flag (B2.6.9) */
    mov     x0, #SMP_ST_JOINED
    str     x0, [x26, #SMP_L_STATE]

#ifdef AMINDS_SMP_FAULT_TEST
    /* ADR-0074 D8.4 (Q4): the sitting-only fault image. Each core waits 2 s on the counter so that
     * core 0's [SMP] boot lines (printed synchronously right after the releases) are out before any
     * fault; the first status line comes about 5 s after the release and already carries the latched
     * WARNINGs (R0535 Gate 4 F3, reworded by R0539). Then core 2 loads from an address whose
     * level-1 descriptor is invalid, core 3 executes hvc, core 1 stays healthy. */
    mrs     x1, cntfrq_el0
    lsl     x1, x1, #(SMP_FAULT_DELAY_S - 1) /* 2 s = CNTFRQ << 1 */
    mrs     x2, cntpct_el0
    add     x1, x1, x2
smp_test_wait:
    mrs     x2, cntpct_el0
    cmp     x2, x1
    b.lo    smp_test_wait
    cmp     x21, #2
    b.eq    smp_test_abort
    cmp     x21, #3
    b.eq    smp_test_hvc
    b       smp_idle                         /* core 1: healthy */
smp_test_abort:
    movz    x1, #0x10, lsl #32               /* 0x10_0000_0000: level-1 index 64, an invalid descriptor */
    ldr     x0, [x1]
    b       smp_halt
smp_test_hvc:
    hvc     #0
    b       smp_halt
#endif

smp_idle:
#ifdef AM_CORES
    /* R0542 (ADR-0081 D2.1, RATIFIED by Francesco 2026-10-12): in a cores image core 1 leaves the idle loop for Denise's worker
     * (smp_den_worker.S); cores 2 and 3 keep the wfe loop below. AMINDS_SMP_BARRIER is refused with AMINDS_SMP_CORES (both claim it). */
    cmp     x21, #1
    b.eq    smp_den_worker
#endif
#ifdef AM_CORES_FLIP
    /* R0546 (ADR-0084 D1.1, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"): in a flip-core image core 2
     * leaves the idle loop for the flip worker (smp_flip_worker.S), after the core-1 branch; core 3 keeps the wfe loop below. AMINDS_SMP_BARRIER
     * is refused with AMINDS_FLIP_CORE (refusal (16)). */
    cmp     x21, #2
    b.eq    smp_flip_worker
#endif
#ifdef AM_CORES_FLIP_DIAG_WATCH
    /* R0546 GATE 4 FINDING B1-HANG, DIAGNOSTIC kernel D7 only (-DAMINDS_FLIP_DIAG=D7; Francesco, 2026-10-17: "a", core 3's use disclosed to him
     * as a departure from ADR-0084 D1.1 for this diagnosis only): core 3 leaves the idle loop for the watchdog (flip_diag_watch.c), on its own
     * stack in the area outside .data/.bss; every other image keeps core 3 in the wfe loop below. */
    cmp     x21, #3
    b.eq    am_fdw_core3
#endif
#ifdef AMINDS_SMP_BARRIER
    b       smp_bar_worker                   /* ADR-0075 D8: the idle loop continues in smp_bar_worker.S (assembly, no call) */
#else
    wfe
    ldr     x0, [x26, #SMP_L_WAKES]
    add     x0, x0, #1
    str     x0, [x26, #SMP_L_WAKES]
    b       smp_idle
#endif

smp_park:
smp_halt:
    wfe
    b       smp_halt

/* ------------------------------------------------------------------ the vectors */

/* one slot: 0x80 bytes, its number in w15, then the common handler (ADR-0074 D6.1) */
    .macro SMP_SLOT idx, handler
    .balign 0x80
    mov     w15, #\idx
    b       \handler
    .endm

    .macro SMP_TABLE handler
    SMP_SLOT 0, \handler
    SMP_SLOT 1, \handler
    SMP_SLOT 2, \handler
    SMP_SLOT 3, \handler
    SMP_SLOT 4, \handler
    SMP_SLOT 5, \handler
    SMP_SLOT 6, \handler
    SMP_SLOT 7, \handler
    SMP_SLOT 8, \handler
    SMP_SLOT 9, \handler
    SMP_SLOT 10, \handler
    SMP_SLOT 11, \handler
    SMP_SLOT 12, \handler
    SMP_SLOT 13, \handler
    SMP_SLOT 14, \handler
    SMP_SLOT 15, \handler
    .balign 0x80
    .endm

    .section ".text.smp_vec", "ax"
    .balign 2048
    .global smp_vectors_el2
smp_vectors_el2:
    SMP_TABLE smp_fault_el2
    .balign 2048
    .global smp_vectors_el1
smp_vectors_el1:
    SMP_TABLE smp_fault_el1

    .section ".text.smp", "ax"
smp_fault_el2:                               /* EL2 never enables its MMU: the early slot */
    mrs     x0, mpidr_el1
    and     x0, x0, #0xff
    sub     x0, x0, #1
    cmp     x0, #SMP_NSEC
    b.hs    smp_halt
    adrp    x1, g_smp_rec
    add     x1, x1, :lo12:g_smp_rec
    add     x1, x1, x0, lsl #SMP_REC_SHIFT
    mrs     x2, esr_el2
    mrs     x3, elr_el2
    mrs     x4, far_el2
    mrs     x5, spsr_el2
    str     x15, [x1, #SMP_E_F_VEC]
    str     x2, [x1, #SMP_E_F_ESR]
    str     x3, [x1, #SMP_E_F_ELR]
    str     x4, [x1, #SMP_E_F_FAR]
    str     x5, [x1, #SMP_E_F_SPSR]
    mov     x6, #2
    str     x6, [x1, #SMP_E_F_CUREL]
    dsb     sy
    mov     x6, #1
    str     x6, [x1, #SMP_E_F_VALID]
    dsb     sy
    b       smp_halt

smp_fault_el1:
    mrs     x0, mpidr_el1
    and     x0, x0, #0xff
    cbz     x0, smp_core0_fault
    sub     x0, x0, #1
    cmp     x0, #SMP_NSEC
    b.hs    smp_halt
    adrp    x1, g_smp_rec
    add     x1, x1, :lo12:g_smp_rec
    add     x1, x1, x0, lsl #SMP_REC_SHIFT
    mrs     x2, esr_el1
    mrs     x3, elr_el1
    mrs     x4, far_el1
    mrs     x5, spsr_el1
    mrs     x7, sctlr_el1
    tbnz    x7, #2, smp_fault_el1_late       /* SCTLR_EL1.C: cacheable since the join */
    str     x15, [x1, #SMP_E_F_VEC]
    str     x2, [x1, #SMP_E_F_ESR]
    str     x3, [x1, #SMP_E_F_ELR]
    str     x4, [x1, #SMP_E_F_FAR]
    str     x5, [x1, #SMP_E_F_SPSR]
    mov     x6, #1
    str     x6, [x1, #SMP_E_F_CUREL]
    dsb     sy
    str     x6, [x1, #SMP_E_F_VALID]
    dsb     sy
    b       smp_halt
smp_fault_el1_late:
    add     x1, x1, #SMP_LATE_OFF
    str     x15, [x1, #SMP_L_F_VEC]
    str     x2, [x1, #SMP_L_F_ESR]
    str     x3, [x1, #SMP_L_F_ELR]
    str     x4, [x1, #SMP_L_F_FAR]
    str     x5, [x1, #SMP_L_F_SPSR]
    mov     x6, #1
    str     x6, [x1, #SMP_L_F_CUREL]
    dsb     sy
    str     x6, [x1, #SMP_L_F_VALID]
    dsb     sy
    mov     x6, #SMP_ST_FAULT
    str     x6, [x1, #SMP_L_STATE]
    dsb     sy
    b       smp_halt

smp_core0_fault:                             /* core 0, EL1h, Q2: a named stop instead of a silent one */
    adrp    x5, g_smp_c0_faulted             /* one-shot (m8): a fault inside smp_core0_fatal or the */
    add     x5, x5, :lo12:g_smp_c0_faulted   /* console's wait hook halts instead of re-entering for ever */
    ldr     x6, [x5]
    cbnz    x6, smp_halt
    mov     x6, #1
    str     x6, [x5]
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    mrs     x3, spsr_el1
    mov     x4, x15
    adrp    x5, g_smp_c0_fatal_stack
    add     x5, x5, :lo12:g_smp_c0_fatal_stack
    add     x5, x5, #SMP_C0_FATAL_STACK_SIZE
    mov     sp, x5
    bl      smp_core0_fatal
    b       smp_halt
smp_core0_fault_end:
