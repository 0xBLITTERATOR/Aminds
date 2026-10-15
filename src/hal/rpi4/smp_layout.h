/*
 * smp_layout.h -- R0535 (ADR-0074). The numbers the assembly (smp_entry.S) and the C
 * (smp_rpi4.c) share, as plain macros: no C declaration, so assembly may include it.
 *
 * Normative listing: releases/R0535_Secondary_Release/specs/secondary_release.md 2.2.
 * Every offset below is the record's ONLY layout: smp_rpi4.h checks its C struct against
 * these with _Static_assert, and smp_entry.S uses them directly.
 */
#ifndef AMINDS_HAL_RPI4_SMP_LAYOUT_H
#define AMINDS_HAL_RPI4_SMP_LAYOUT_H

#define SMP_NSEC            3          /* cores 1..3: record index = core - 1 */
#define SMP_REC_SHIFT       9
#define SMP_REC_SIZE        512        /* 1 << SMP_REC_SHIFT */
#define SMP_LATE_OFF        0x100      /* the late area's offset inside a record */
#define SMP_STACK_SHIFT     14
#define SMP_STACK_SIZE      16384      /* 1 << SMP_STACK_SHIFT, = link.ld:93 (. = . + 0x4000), tied by R26 */
#define SMP_C0_FATAL_STACK_SIZE 4096

#define SMP_SPIN_BASE       0xD8       /* spin_cpu0; core n waits at +8*n (armstub8.S:176-193) */
#define SMP_TIMEOUT_DIV     100        /* 10 ms = CNTFRQ / 100 */
#define SMP_FREQ_DEFAULT    54000000   /* V3b: the board's CNTFRQ */
#define SMP_FAULT_DELAY_S   2          /* AMINDS_SMP_FAULT_TEST only */

/* L_STATE values */
#define SMP_ST_NONE         0
#define SMP_ST_JOINED       1
#define SMP_ST_FAULT        2

/* a 64-bit constant usable from C (ull suffix) and from assembly (gas does not take the suffix) */
#ifdef __ASSEMBLER__
#define SMP_ULL(x)          x
#else
#define SMP_ULL(x)          x##ull
#endif
#define SMP_CANARY          SMP_ULL(0x53544B43414E4152)   /* "STKCANAR": the stack's lowest 8 bytes */
#define SMP_STK_PATTERN     SMP_ULL(0xA55AA55AA55AA55A)   /* the stack proof's pattern */

/* values the secondary writes, taken from the core-0 path they must equal. These are SECOND
 * COPIES (Manifest 16.3): tests/check_smp_release.sh R26 ties each to its source and fails
 * if either side moves. smp_entry.S uses the macros, never the literals. */
#define SMP_SCTLR_EL1_INIT  0x30D00800 /* boot.S:106 (ldr x0, =0x30D00800 ; msr sctlr_el1) */
#define SMP_SPSR_EL1H       0x3C5      /* boot.S:110 (mov x0, #0x3C5 ; msr spsr_el2): EL1h, DAIF masked */
#define SMP_SCTLR_MCI       0x1005     /* M (bit 0) | C (bit 2) | I (bit 12), mmu.c:64-66 */

/* g_smp_param (one 64-byte line, core 0 the only writer) */
#define SMP_P_TTBR0         0x00
#define SMP_P_MAIR          0x08
#define SMP_P_TCR           0x10

/* a record's EARLY area: offsets from the record base; written by the secondary only, MMU off
 * (Device-nGnRnE stores), never accessed cacheably by it */
#define SMP_E_STEP          0x00
#define SMP_E_ENTRY_X0      0x08
#define SMP_E_CUREL         0x10
#define SMP_E_MIDR          0x18
#define SMP_E_MPIDR         0x20
#define SMP_E_SCTLR_EL2     0x28
#define SMP_E_HCR_EL2       0x30
#define SMP_E_ACTLR_EL2     0x38
#define SMP_E_CPUACTLR      0x40
#define SMP_E_CPUECTLR0     0x48
#define SMP_E_CPUECTLR1     0x50
#define SMP_E_CNTFRQ        0x58
#define SMP_E_DAIF          0x60
#define SMP_E_CPTR_EL2      0x68
#define SMP_E_CPACR_EL1     0x70
#define SMP_E_CNTHCTL_EL2   0x78
#define SMP_E_MDCR_EL2      0x80
#define SMP_E_CNTKCTL_EL1   0x88
#define SMP_E_CPTR_AFTER    0x90
#define SMP_E_CPACR_AFTER   0x98
#define SMP_E_F_VALID       0xC0
#define SMP_E_F_VEC         0xC8
#define SMP_E_F_ESR         0xD0
#define SMP_E_F_ELR         0xD8
#define SMP_E_F_FAR         0xE0
#define SMP_E_F_SPSR        0xE8
#define SMP_E_F_CUREL       0xF0

/* a record's LATE area: offsets from the record base + SMP_LATE_OFF; written by the
 * secondary only, MMU and caches on (cacheable) */
#define SMP_L_STATE         0x00
#define SMP_L_ARRIVAL       0x08
#define SMP_L_FPCR          0x10
#define SMP_L_FP_OK         0x18
#define SMP_L_SCTLR_EL1     0x20
#define SMP_L_TTBR0         0x28
#define SMP_L_STEP          0x30
#define SMP_L_STK_OK        0x38
#define SMP_L_WAKES         0x40
#define SMP_L_F_VALID       0x80
#define SMP_L_F_VEC         0x88
#define SMP_L_F_ESR         0x90
#define SMP_L_F_ELR         0x98
#define SMP_L_F_FAR         0xA0
#define SMP_L_F_SPSR        0xA8
#define SMP_L_F_CUREL       0xB0
#define SMP_L_SP            0xC0

#ifdef AM_CORES
/* R0542 (ADR-0081 D2.4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): the cores worker's
 * descriptor g_den_ctx (smp_den_ctx.h), three 8-byte words core 0 fills by address-of before the release; smp_den_worker.S loads them at
 * these offsets and smp_den_ctx.c _Static_asserts its struct against them. Only in images built with AMINDS_SMP_CORES (AM_CORES), so the
 * default images' view of this file is the base's. */
#define CTX_PUB             0          /* &machine.cores.P.pub             */
#define CTX_REPL            8          /* &machine.denise.replayed_serial  */
#define CTX_CORES           16         /* &machine.cores                   */

#endif
#ifdef AM_CORES_FLIP
/* R0546 (ADR-0084 D1.2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; SPEC 2.1, 4.1): the flip
 * worker's descriptor g_flip_ctx (smp_flip_ctx.h), ONE 8-byte word - the address of the shared block - that core 0 fills by address-of before the
 * release; smp_flip_worker.S loads it at FCTX_SHARED on every pass of its wait and reaches ctl.start at FW_CTL_OFF from it. smp_flip_ctx.c
 * _Static_asserts the struct and the block against both. Only in images built with AMINDS_FLIP_CORE (AM_CORES_FLIP), as CTX_* is under AM_CORES,
 * so every other image's view of this file is the base's. */
#define FCTX_SHARED         0          /* g_flip_ctx.shared = &g_flip_shared                  */
#define FW_CTL_OFF          256        /* offsetof(fc_shared_t, ctl): ctl.start is its first word */

#endif
#endif
