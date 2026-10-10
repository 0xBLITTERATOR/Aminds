/*
 * smp_rpi4.h -- R0535 (ADR-0074, specs/secondary_release.md 2.3). Includes <stdint.h>, <stddef.h> and
 * smp_layout.h only: no machine header (invariant I8).
 *
 * Exists only in AMINDS_SMP images (main.c includes it under #ifdef AMINDS_SMP). Declares the four public
 * functions and the symbols the assembly (smp_entry.S) and the C (smp_rpi4.c) share; nothing else is exported.
 */
#ifndef AMINDS_HAL_RPI4_SMP_RPI4_H
#define AMINDS_HAL_RPI4_SMP_RPI4_H

#include <stdint.h>
#include <stddef.h>
#include "smp_layout.h"

/* One secondary's record: 512 bytes, 256-aligned. The early area is written only by the
 * secondary with its data cache off; the late area only by the secondary after the join. */
typedef struct {
    /* early area (offset 0x000) */
    uint64_t e_step;        /* 0x00 */
    uint64_t e_entry_x0;    /* 0x08 */
    uint64_t e_curel;       /* 0x10 */
    uint64_t e_midr;        /* 0x18 */
    uint64_t e_mpidr;       /* 0x20 */
    uint64_t e_sctlr_el2;   /* 0x28 */
    uint64_t e_hcr_el2;     /* 0x30 */
    uint64_t e_actlr_el2;   /* 0x38 */
    uint64_t e_cpuactlr;    /* 0x40 */
    uint64_t e_cpuectlr0;   /* 0x48 */
    uint64_t e_cpuectlr1;   /* 0x50 */
    uint64_t e_cntfrq;      /* 0x58 */
    uint64_t e_daif;        /* 0x60 */
    uint64_t e_cptr_el2;    /* 0x68 */
    uint64_t e_cpacr_el1;   /* 0x70 */
    uint64_t e_cnthctl_el2; /* 0x78 */
    uint64_t e_mdcr_el2;    /* 0x80 */
    uint64_t e_cntkctl_el1; /* 0x88 */
    uint64_t e_cptr_after;  /* 0x90 */
    uint64_t e_cpacr_after; /* 0x98 */
    uint64_t e_spare0[4];   /* 0xA0 */
    uint64_t e_f_valid;     /* 0xC0 */
    uint64_t e_f_vec;       /* 0xC8 */
    uint64_t e_f_esr;       /* 0xD0 */
    uint64_t e_f_elr;       /* 0xD8 */
    uint64_t e_f_far;       /* 0xE0 */
    uint64_t e_f_spsr;      /* 0xE8 */
    uint64_t e_f_curel;     /* 0xF0 */
    uint64_t e_spare1;      /* 0xF8 */
    /* late area (offset 0x100) */
    uint64_t l_state;       /* +0x00 */
    uint64_t l_arrival;     /* +0x08 */
    uint64_t l_fpcr;        /* +0x10 */
    uint64_t l_fp_ok;       /* +0x18 */
    uint64_t l_sctlr_el1;   /* +0x20 */
    uint64_t l_ttbr0;       /* +0x28 */
    uint64_t l_step;        /* +0x30 */
    uint64_t l_stk_ok;      /* +0x38 */
    uint64_t l_wakes;       /* +0x40 */
    uint64_t l_spare0[7];   /* +0x48 */
    uint64_t l_f_valid;     /* +0x80 */
    uint64_t l_f_vec;       /* +0x88 */
    uint64_t l_f_esr;       /* +0x90 */
    uint64_t l_f_elr;       /* +0x98 */
    uint64_t l_f_far;       /* +0xA0 */
    uint64_t l_f_spsr;      /* +0xA8 */
    uint64_t l_f_curel;     /* +0xB0 */
    uint64_t l_spare1;      /* +0xB8 */
    uint64_t l_sp;          /* +0xC0 */
    uint64_t l_spare2[7];   /* +0xC8 */
} smp_rec_t;

typedef struct {
    uint64_t ttbr0;         /* SMP_P_TTBR0 */
    uint64_t mair;          /* SMP_P_MAIR  */
    uint64_t tcr;           /* SMP_P_TCR   */
    uint64_t spare[5];
} smp_param_t;

_Static_assert(sizeof(smp_rec_t) == SMP_REC_SIZE, "record size");
_Static_assert(sizeof(smp_param_t) == 64, "param line");
#define SMP_CHK_E(f, o) _Static_assert(offsetof(smp_rec_t, f) == (o), #f)
#define SMP_CHK_L(f, o) _Static_assert(offsetof(smp_rec_t, f) == SMP_LATE_OFF + (o), #f)
SMP_CHK_E(e_step, SMP_E_STEP); SMP_CHK_E(e_entry_x0, SMP_E_ENTRY_X0); SMP_CHK_E(e_curel, SMP_E_CUREL);
SMP_CHK_E(e_midr, SMP_E_MIDR); SMP_CHK_E(e_mpidr, SMP_E_MPIDR); SMP_CHK_E(e_sctlr_el2, SMP_E_SCTLR_EL2);
SMP_CHK_E(e_hcr_el2, SMP_E_HCR_EL2); SMP_CHK_E(e_actlr_el2, SMP_E_ACTLR_EL2); SMP_CHK_E(e_cpuactlr, SMP_E_CPUACTLR);
SMP_CHK_E(e_cpuectlr0, SMP_E_CPUECTLR0); SMP_CHK_E(e_cpuectlr1, SMP_E_CPUECTLR1); SMP_CHK_E(e_cntfrq, SMP_E_CNTFRQ);
SMP_CHK_E(e_daif, SMP_E_DAIF); SMP_CHK_E(e_cptr_el2, SMP_E_CPTR_EL2); SMP_CHK_E(e_cpacr_el1, SMP_E_CPACR_EL1);
SMP_CHK_E(e_cnthctl_el2, SMP_E_CNTHCTL_EL2); SMP_CHK_E(e_mdcr_el2, SMP_E_MDCR_EL2); SMP_CHK_E(e_cntkctl_el1, SMP_E_CNTKCTL_EL1);
SMP_CHK_E(e_cptr_after, SMP_E_CPTR_AFTER); SMP_CHK_E(e_cpacr_after, SMP_E_CPACR_AFTER);
SMP_CHK_E(e_f_valid, SMP_E_F_VALID); SMP_CHK_E(e_f_vec, SMP_E_F_VEC); SMP_CHK_E(e_f_esr, SMP_E_F_ESR);
SMP_CHK_E(e_f_elr, SMP_E_F_ELR); SMP_CHK_E(e_f_far, SMP_E_F_FAR); SMP_CHK_E(e_f_spsr, SMP_E_F_SPSR); SMP_CHK_E(e_f_curel, SMP_E_F_CUREL);
SMP_CHK_L(l_state, SMP_L_STATE); SMP_CHK_L(l_arrival, SMP_L_ARRIVAL); SMP_CHK_L(l_fpcr, SMP_L_FPCR);
SMP_CHK_L(l_fp_ok, SMP_L_FP_OK); SMP_CHK_L(l_sctlr_el1, SMP_L_SCTLR_EL1); SMP_CHK_L(l_ttbr0, SMP_L_TTBR0);
SMP_CHK_L(l_step, SMP_L_STEP); SMP_CHK_L(l_stk_ok, SMP_L_STK_OK); SMP_CHK_L(l_wakes, SMP_L_WAKES);
SMP_CHK_L(l_f_valid, SMP_L_F_VALID); SMP_CHK_L(l_f_vec, SMP_L_F_VEC); SMP_CHK_L(l_f_esr, SMP_L_F_ESR);
SMP_CHK_L(l_f_elr, SMP_L_F_ELR); SMP_CHK_L(l_f_far, SMP_L_F_FAR); SMP_CHK_L(l_f_spsr, SMP_L_F_SPSR);
SMP_CHK_L(l_f_curel, SMP_L_F_CUREL); SMP_CHK_L(l_sp, SMP_L_SP);
_Static_assert(offsetof(smp_param_t, ttbr0) == SMP_P_TTBR0 && offsetof(smp_param_t, mair) == SMP_P_MAIR
               && offsetof(smp_param_t, tcr) == SMP_P_TCR, "param offsets");
_Static_assert(SMP_REC_SIZE == (1 << SMP_REC_SHIFT) && SMP_STACK_SIZE == (1 << SMP_STACK_SHIFT), "shifts");

/* the four system registers smp_rd_sysreg() can read (small integers, not hardware encodings) */
#define SMP_SR_SCTLR_EL1 0
#define SMP_SR_TTBR0_EL1 1
#define SMP_SR_MAIR_EL1  2
#define SMP_SR_TCR_EL1   3

void smp_rpi4_core0_vectors(void);   /* VBAR_EL1 <- smp_vectors_el1; isb. Called once, before mmu_enable (Q2). */
void smp_rpi4_release_all(void);     /* ADR-0074 D2: refuse, or publish, release 1..3, print the three lines.   */
void smp_rpi4_status_field(void);    /* D10: " smp=a/3 wk=x/y/z" and the latched WARNINGs; core 0 only.         */
void smp_core0_fatal(uint64_t esr, uint64_t elr, uint64_t far_, uint64_t spsr, uint64_t vec)
        __attribute__((noreturn));   /* called from smp_core0_fault (assembly) only.                            */
#ifdef AMINDS_SMP_BARRIER
unsigned smp_rpi4_usable_mask(void); /* R0536 (ADR-0075 D6): bit n-1 = core n arrived, no fault, canary intact; core 0 only. */
#endif

extern void smp_secondary_entry(void);                   /* smp_entry.S; its address goes into the spin word */
extern char smp_vectors_el1[], smp_vectors_el2[];        /* smp_entry.S, 2 KiB aligned                       */
extern smp_rec_t   g_smp_rec[SMP_NSEC];                  /* smp_rpi4.c, aligned(256)                         */
extern smp_param_t g_smp_param;                          /* aligned(64)                                      */
extern uint8_t     g_smp_stack[SMP_NSEC][SMP_STACK_SIZE];         /* aligned(64)                             */
extern uint8_t     g_smp_c0_fatal_stack[SMP_C0_FATAL_STACK_SIZE]; /* aligned(16)                             */
extern uint64_t    g_smp_c0_faulted;                              /* one-shot guard of smp_core0_fault (m8)   */

#endif
