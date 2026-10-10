/*
 * smp_rpi4.c -- R0535 (ADR-0074; specs/secondary_release.md 2.5). Core 0's side of the secondary release.
 *
 * Only in AMINDS_SMP images (src/hal/rpi4/CMakeLists.txt adds it, compiled -fno-lto so that
 * tests/check_smp_release.sh R2/R3 can read real machine code in its object). Core 0 alone runs this file:
 *
 *   smp_rpi4_core0_vectors()  VBAR_EL1 <- the EL1 table, before mmu_enable (Q2: a fault on core 0 is named), then
 *                             the proof of boot.S's FP/SIMD enable: one fpcr read (R0539, ADR-0078 D3);
 *   smp_rpi4_release_all()    after mmu_enable, once: refuse, or publish core 0's MAIR/TCR/TTBR0, release
 *                             cores 1, 2, 3 one at a time through the firmware's spin table, wait for each at
 *                             most 10 ms, print the [SMP] line(s): one compact line when every core is nominal, else
 *                             one detailed line per core (ADR-0074 D2, D10; ADR-0078 D4);
 *   smp_rpi4_status_field()   on every Kickstart status line: " smp=a/3 wk=x/y/z" and the latched WARNINGs;
 *   smp_core0_fatal()         core 0's FATAL line, from smp_entry.S's smp_core0_fault, then the board halts.
 *
 * THE READ PROTOCOL (invariant I4): every load of a record word or a spin word is `dc civac` on its address,
 * `dsb sy`, then the load - smp_fetch, the ONLY function that loads one. On target it is one asm block, so the
 * optimiser cannot put anything between the three (C3); the host test composes it from separate seams.
 *
 * ONE WRITER TO SHARED MEMORY: every store this unit makes to memory another agent reads is smp_wr64, whose
 * first argument is a spin word, a g_smp_param field or a stack-base canary (R16). Core 0 never writes a
 * record line after the .bss clear (I3).
 *
 * Grades and reasons are ADR-0074's; this file restates none of them beyond what a reader of the code needs.
 */
#include <stdint.h>
#include <stddef.h>
#include "uart0.h"
#include "smp_layout.h"
#include "smp_rpi4.h"

/* ADR-0078 D4: the research images (the fault test, the barrier, the line profile) always print the three detailed lines,
 * which their captures and checkers parse; a default image prints one compact line when every core is nominal. */
#if defined(AMINDS_SMP_FAULT_TEST) || defined(AMINDS_SMP_BARRIER) || defined(AMINDS_LINE_PROFILE)
#define SMP_LONG_LINES 1
#endif

/* ---- storage (the assembly names these; .bss, cleared by boot.S with the MMU off before kernel_main) ------- */

smp_rec_t   g_smp_rec[SMP_NSEC] __attribute__((aligned(256)));
smp_param_t g_smp_param __attribute__((aligned(64)));
uint8_t     g_smp_stack[SMP_NSEC][SMP_STACK_SIZE] __attribute__((aligned(64)));
uint8_t     g_smp_c0_fatal_stack[SMP_C0_FATAL_STACK_SIZE] __attribute__((aligned(16)));
uint64_t    g_smp_c0_faulted;

/* ---- the seams (R0534's pattern: all hardware access here) --------------------------------------------- */

#ifndef SMP_HOST_SEAM
static inline uint64_t smp_rd_counter(void)  { uint64_t v; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v)); return v; }
static inline uint64_t smp_rd_freq(void)     { uint64_t v; __asm__ volatile("mrs %0, cntfrq_el0"  : "=r"(v)); return v; }
static inline uint64_t smp_rd_sysreg(unsigned id)           /* SMP_SR_SCTLR_EL1 | _TTBR0_EL1 | _MAIR_EL1 | _TCR_EL1 */
{   uint64_t v = 0;
    switch (id) {
    case SMP_SR_SCTLR_EL1: __asm__ volatile("mrs %0, sctlr_el1" : "=r"(v)); break;
    case SMP_SR_TTBR0_EL1: __asm__ volatile("mrs %0, ttbr0_el1" : "=r"(v)); break;
    case SMP_SR_MAIR_EL1:  __asm__ volatile("mrs %0, mair_el1"  : "=r"(v)); break;
    case SMP_SR_TCR_EL1:   __asm__ volatile("mrs %0, tcr_el1"   : "=r"(v)); break;
    default: break; }
    return v; }
/* the read protocol (I4), target form: one block - `dc civac`, `dsb sy`, `ldr`, in this order, nothing between */
static inline uint64_t smp_fetch(uintptr_t a)
{   uint64_t v;
    __asm__ volatile("dc civac, %1\n\tdsb sy\n\tldr %0, [%1]" : "=r"(v) : "r"(a) : "memory");
    return v; }
static inline void     smp_wr64(uintptr_t a, uint64_t v)  { __asm__ volatile("str %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline void     smp_dc_cvac(uintptr_t a)           { __asm__ volatile("dc cvac, %0"  :: "r"(a) : "memory"); }
static inline void     smp_dsb_sy(void)                   { __asm__ volatile("dsb sy" ::: "memory"); }
static inline void     smp_sev(void)                      { __asm__ volatile("sev" ::: "memory"); }
static inline void     smp_wr_vbar_el1(uint64_t v)        { __asm__ volatile("msr vbar_el1, %0\n\tisb" :: "r"(v) : "memory"); }
static inline uint64_t smp_rd_fpcr(void)                  { uint64_t v; __asm__ volatile("mrs %0, fpcr" : "=r"(v) :: "memory"); return v; }
static inline uintptr_t smp_entry_addr(void)              { return (uintptr_t)smp_secondary_entry; }
/* noreturn: without it GCC cannot see that smp_core0_fatal (noreturn) does not return, and -Werror stops the build */
static inline __attribute__((noreturn)) void smp_halt_forever(void) { for (;;) { __asm__ volatile("wfe"); } }
#else   /* host test: the same protocol from separate seams (supplied by the test, defined before it includes this file) */
static uint64_t smp_fetch(uintptr_t a) { smp_dc_civac(a); smp_dsb_sy(); return smp_rd64(a); }
#endif

/* ---- addresses ------------------------------------------------------------------------------------------- */

#define SMP_SPIN_WORD(n)   ((uintptr_t)(SMP_SPIN_BASE + 8u * (unsigned)(n)))
#define SMP_REC_EARLY(n)   ((uintptr_t)&g_smp_rec[(n) - 1])
#define SMP_REC_LATE(n)    (SMP_REC_EARLY(n) + SMP_LATE_OFF)
#define SMP_STACK_BASE(n)  ((uintptr_t)g_smp_stack[(n) - 1])

/* ---- private state (core 0 only, plain statics) ---------------------------------------------------------- */

typedef enum { SMP_R_NONE = 0, SMP_R_SPIN_NONZERO, SMP_R_ARRIVED, SMP_R_TIMEOUT } smp_result_t;
typedef struct { int valid; int late; uint64_t esr, elr, far_, spsr, vec, el; } smp_fault_t;   /* latched */
static struct { int released; smp_result_t result[SMP_NSEC + 1]; int arrived[SMP_NSEC + 1];
                smp_fault_t fault[SMP_NSEC + 1]; int canary_bad[SMP_NSEC + 1];
                uint64_t ttbr0; } g_smp;     /* index = core number; ttbr0 = the value core 0 published (join=ok) */

/* what smp_release_core hands back: the result, the snapshot, the timing (it prints nothing) */
typedef struct {
    smp_result_t result;
    uint64_t spin;          /* the pre-check's read of the spin word                      */
    uint64_t freq;          /* CNTFRQ_EL0, or SMP_FREQ_DEFAULT if it read 0                 */
    uint64_t t0, seen;      /* the counter before the store; at the poll's exit (both exits) */
    uint64_t spin_after;    /* the spin word read back after the wait                       */
    smp_rec_t rec;          /* the snapshot: the named fields only (spares stay 0)          */
} smp_rel_t;

/* ---- formatting (own helpers, no printf; each buffer is local to its call) -------------------------------- */

static void smp_put_hex(uint64_t v, unsigned digits)        /* "0x" + digits uppercase hex (H16, H8, the EC's 2) */
{
    static const char k_hex[] = "0123456789ABCDEF";
    char b[2 + 16 + 1];
    unsigned i;

    b[0] = '0';
    b[1] = 'x';
    for (i = 0; i < digits; i++) {
        b[2 + i] = k_hex[(v >> (4u * (digits - 1u - i))) & 0xFu];
    }
    b[2 + digits] = '\0';
    uart0_puts(b);
}

static void smp_put_dec(uint64_t v)                           /* D: unpadded decimal */
{
    char b[21];
    unsigned i = sizeof b - 1u;

    b[i] = '\0';
    do {
        b[--i] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);
    uart0_puts(&b[i]);
}

/* ticks -> microseconds without overflow: floor(d * 1e6 / f), split as q*1e6 + floor(r*1e6/f) */
static uint64_t smp_ticks_us(uint64_t d, uint64_t f)
{
    return (d / f) * 1000000u + ((d % f) * 1000000u) / f;
}

static uint64_t smp_freq(void)
{
    const uint64_t f = smp_rd_freq();

    return (f != 0u) ? f : (uint64_t)SMP_FREQ_DEFAULT;
}

/* the EC names whose ESR table rows are quoted in docs/sources/ddi0487_md_esr_ec_rows.txt (ADR-0074 D6.6) */
static const char *smp_ec_name(uint64_t ec)
{
    switch (ec) {
    case 0x00: return "unknown";
    case 0x07: return "fp-simd-trap";
    case 0x15: return "svc64";
    case 0x16: return "hvc64";
    case 0x18: return "sysreg-trap";
    case 0x20: return "iabt-lower";
    case 0x21: return "iabt-same";
    case 0x22: return "pc-align";
    case 0x24: return "dabt-lower";
    case 0x25: return "dabt-same";
    case 0x26: return "sp-align";
    default:   return NULL;
    }
}

/* ---- the snapshot: exactly the named fields of the early and late areas, through smp_fetch (T18) ---------- */

#define SMP_SNAP_E(f, o) (r->f = smp_fetch(e + (o)))
#define SMP_SNAP_L(f, o) (r->f = smp_fetch(l + (o)))

static void smp_snapshot(unsigned n, smp_rec_t *r)
{
    const uintptr_t e = SMP_REC_EARLY(n);
    const uintptr_t l = SMP_REC_LATE(n);

    SMP_SNAP_E(e_step, SMP_E_STEP);           SMP_SNAP_E(e_entry_x0, SMP_E_ENTRY_X0);
    SMP_SNAP_E(e_curel, SMP_E_CUREL);         SMP_SNAP_E(e_midr, SMP_E_MIDR);
    SMP_SNAP_E(e_mpidr, SMP_E_MPIDR);         SMP_SNAP_E(e_sctlr_el2, SMP_E_SCTLR_EL2);
    SMP_SNAP_E(e_hcr_el2, SMP_E_HCR_EL2);     SMP_SNAP_E(e_actlr_el2, SMP_E_ACTLR_EL2);
    SMP_SNAP_E(e_cpuactlr, SMP_E_CPUACTLR);   SMP_SNAP_E(e_cpuectlr0, SMP_E_CPUECTLR0);
    SMP_SNAP_E(e_cpuectlr1, SMP_E_CPUECTLR1); SMP_SNAP_E(e_cntfrq, SMP_E_CNTFRQ);
    SMP_SNAP_E(e_daif, SMP_E_DAIF);           SMP_SNAP_E(e_cptr_el2, SMP_E_CPTR_EL2);
    SMP_SNAP_E(e_cpacr_el1, SMP_E_CPACR_EL1); SMP_SNAP_E(e_cnthctl_el2, SMP_E_CNTHCTL_EL2);
    SMP_SNAP_E(e_mdcr_el2, SMP_E_MDCR_EL2);   SMP_SNAP_E(e_cntkctl_el1, SMP_E_CNTKCTL_EL1);
    SMP_SNAP_E(e_cptr_after, SMP_E_CPTR_AFTER); SMP_SNAP_E(e_cpacr_after, SMP_E_CPACR_AFTER);
    SMP_SNAP_E(e_f_valid, SMP_E_F_VALID);     SMP_SNAP_E(e_f_vec, SMP_E_F_VEC);
    SMP_SNAP_E(e_f_esr, SMP_E_F_ESR);         SMP_SNAP_E(e_f_elr, SMP_E_F_ELR);
    SMP_SNAP_E(e_f_far, SMP_E_F_FAR);         SMP_SNAP_E(e_f_spsr, SMP_E_F_SPSR);
    SMP_SNAP_E(e_f_curel, SMP_E_F_CUREL);
    SMP_SNAP_L(l_state, SMP_L_STATE);         SMP_SNAP_L(l_arrival, SMP_L_ARRIVAL);
    SMP_SNAP_L(l_fpcr, SMP_L_FPCR);           SMP_SNAP_L(l_fp_ok, SMP_L_FP_OK);
    SMP_SNAP_L(l_sctlr_el1, SMP_L_SCTLR_EL1); SMP_SNAP_L(l_ttbr0, SMP_L_TTBR0);
    SMP_SNAP_L(l_step, SMP_L_STEP);           SMP_SNAP_L(l_stk_ok, SMP_L_STK_OK);
    SMP_SNAP_L(l_wakes, SMP_L_WAKES);         SMP_SNAP_L(l_f_valid, SMP_L_F_VALID);
    SMP_SNAP_L(l_f_vec, SMP_L_F_VEC);         SMP_SNAP_L(l_f_esr, SMP_L_F_ESR);
    SMP_SNAP_L(l_f_elr, SMP_L_F_ELR);         SMP_SNAP_L(l_f_far, SMP_L_F_FAR);
    SMP_SNAP_L(l_f_spsr, SMP_L_F_SPSR);       SMP_SNAP_L(l_f_curel, SMP_L_F_CUREL);
    SMP_SNAP_L(l_sp, SMP_L_SP);
}

/* ---- the release of one core (ADR-0074 D2.3) -------------------------------------------------------------- */

/* noinline (C3): the three-core loop in smp_rpi4_release_all must not unroll this into three `sev` (R2) */
static __attribute__((noinline)) void smp_release_core(unsigned n, uint64_t freq, smp_rel_t *o)
{
    const uintptr_t w = SMP_SPIN_WORD(n);
    const uint64_t tmo = freq / SMP_TIMEOUT_DIV;             /* 10 ms */
    uint64_t now;

    o->freq = freq;
    o->spin = smp_fetch(w);                                  /* a. the pre-check */
    if (o->spin != 0u) {
        o->result = SMP_R_SPIN_NONZERO;                      /*    no store, no sev */
        return;
    }
    o->t0 = smp_rd_counter();                                /* b. */
    smp_wr64(SMP_SPIN_WORD(n), smp_entry_addr());            /*    the entry's physical address (identity map) */
    smp_dc_cvac(w);                                          /* c. to the PoC: the waiter reads Device */
    smp_dsb_sy();
    smp_sev();
    for (;;) {                                               /* d. bounded: never a hang of core 0 (I5) */
        const int arrived = (smp_fetch(SMP_REC_LATE(n) + SMP_L_STATE) != 0u);

        now = smp_rd_counter();                              /*    read on every iteration, after the fetch (m6) */
        if (arrived) {
            o->result = SMP_R_ARRIVED;
            break;
        }
        if (now - o->t0 >= tmo) {
            o->result = SMP_R_TIMEOUT;
            break;
        }
    }
    o->seen = now;                                           /*    set on both exits */
    smp_snapshot(n, &o->rec);                                /* e. */
    o->spin_after = smp_fetch(w);                            /*    reported on a timeout */
}

/* ---- classification and printing ------------------------------------------------------------------------- */

static void smp_latch_fault(unsigned n, int late, uint64_t vec, uint64_t esr, uint64_t elr, uint64_t far_,
                            uint64_t spsr, uint64_t el)
{
    smp_fault_t *f = &g_smp.fault[n];

    if (f->valid) {
        return;                                              /* the first one wins */
    }
    f->valid = 1;
    f->late = late;
    f->vec = vec;
    f->esr = esr;
    f->elr = elr;
    f->far_ = far_;
    f->spsr = spsr;
    f->el = el;
}

/* a fault in a snapshot: early if its slot is valid, else late if its slot is valid or state says FAULT */
static void smp_latch_from_rec(unsigned n, const smp_rec_t *r)
{
    if (r->e_f_valid != 0u) {
        smp_latch_fault(n, 0, r->e_f_vec, r->e_f_esr, r->e_f_elr, r->e_f_far, r->e_f_spsr, r->e_f_curel);
    } else if (r->l_f_valid != 0u || r->l_state == SMP_ST_FAULT) {
        smp_latch_fault(n, 1, r->l_f_vec, r->l_f_esr, r->l_f_elr, r->l_f_far, r->l_f_spsr, r->l_f_curel);
    }
}

/* fault=none | early:esr=H8,elr=H16,far=H16,el=D,vec=D | late:... - of THIS snapshot */
static void smp_put_fault_token(const smp_rec_t *r)
{
    uint64_t esr, elr, far_, el, vec;

    uart0_puts(" fault=");
    if (r->e_f_valid != 0u) {
        uart0_puts("early:");
        esr = r->e_f_esr; elr = r->e_f_elr; far_ = r->e_f_far; el = r->e_f_curel; vec = r->e_f_vec;
    } else if (r->l_f_valid != 0u || r->l_state == SMP_ST_FAULT) {
        uart0_puts("late:");
        esr = r->l_f_esr; elr = r->l_f_elr; far_ = r->l_f_far; el = r->l_f_curel; vec = r->l_f_vec;
    } else {
        uart0_puts("none");
        return;
    }
    uart0_puts("esr=");  smp_put_hex(esr, 8);
    uart0_puts(",elr="); smp_put_hex(elr, 16);
    uart0_puts(",far="); smp_put_hex(far_, 16);
    uart0_puts(",el=");  smp_put_dec(el);
    uart0_puts(",vec="); smp_put_dec(vec);
}

static void smp_put_core(unsigned n)
{
    uart0_puts("[SMP] core ");
    smp_put_dec(n);
    uart0_puts(": ");
}

/* the three verdicts of a core that arrived (G1's fp=, join=, stk=), and the hyp letters; one definition for both forms */
typedef struct { int fp_ok, join_ok, stk_ok, hyp_b, hyp_c; } smp_judge_t;

static smp_judge_t smp_judge(unsigned n, const smp_rel_t *o, uint64_t canary)
{
    const smp_rec_t *r = &o->rec;
    smp_judge_t j;

    j.fp_ok = (r->l_fp_ok == 1u) && (((r->e_cpacr_after >> 20) & 3u) == 3u) && ((r->e_cptr_after & (1u << 10)) == 0u);
    j.join_ok = ((r->l_sctlr_el1 & SMP_SCTLR_MCI) == SMP_SCTLR_MCI) && (r->l_ttbr0 == g_smp.ttbr0);
    j.stk_ok = (r->l_stk_ok == 1u) && (r->l_sp == SMP_STACK_BASE(n) + SMP_STACK_SIZE) && (canary == SMP_CANARY);
    j.hyp_b = ((r->e_curel >> 2) == 2u);                                                              /* H-B: at EL2 */
    j.hyp_c = (((r->e_sctlr_el2 & SMP_SCTLR_MCI) == 0u) && (r->e_daif == 0x3C0u));                    /* H-C */
    return j;
}

/* a core is nominal when it arrived, every verdict holds and no fault is recorded (ADR-0078 D4) */
static int smp_nominal(unsigned n, const smp_rel_t *o, uint64_t canary)
{
    const smp_rec_t *r = &o->rec;
    smp_judge_t j;

    if (o->result != SMP_R_ARRIVED) {
        return 0;
    }
    j = smp_judge(n, o, canary);
    return j.fp_ok && j.join_ok && j.stk_ok && j.hyp_b && j.hyp_c
           && r->e_f_valid == 0u && r->l_f_valid == 0u && r->l_state != SMP_ST_FAULT;
}

/* G1: a core that arrived */
static void smp_print_arrived(unsigned n, const smp_rel_t *o, uint64_t canary)
{
    const smp_rec_t *r = &o->rec;
    const uint64_t el = r->e_curel >> 2;
    const smp_judge_t j = smp_judge(n, o, canary);
    const int fp_ok = j.fp_ok, join_ok = j.join_ok, stk_ok = j.stk_ok;

    smp_put_core(n);
    uart0_puts("arrived arr_us=");  smp_put_dec(smp_ticks_us(r->l_arrival - o->t0, o->freq));
    uart0_puts(" seen_us=");        smp_put_dec(smp_ticks_us(o->seen - o->t0, o->freq));
    uart0_puts(" el=");             smp_put_dec(el);
    uart0_puts(" midr=");           smp_put_hex(r->e_midr, 16);
    uart0_puts(" mpidr=");          smp_put_hex(r->e_mpidr, 16);
    uart0_puts(" x0=");             smp_put_hex(r->e_entry_x0, 16);
    uart0_puts(" daif=");           smp_put_hex(r->e_daif, 8);
    uart0_puts(" sctlr_el2=");      smp_put_hex(r->e_sctlr_el2, 16);
    uart0_puts(" hcr_el2=");        smp_put_hex(r->e_hcr_el2, 16);
    uart0_puts(" actlr_el2=");      smp_put_hex(r->e_actlr_el2, 16);
    uart0_puts(" cpuactlr=");       smp_put_hex(r->e_cpuactlr, 16);
    uart0_puts(" cpuectlr=");       smp_put_hex(r->e_cpuectlr0, 16);
    uart0_puts("/");                smp_put_hex(r->e_cpuectlr1, 16);
    uart0_puts(" smpen=");
    if ((r->e_cpuectlr0 & 0x40u) != 0u) {
        uart0_puts("found");
    } else if ((r->e_cpuectlr1 & 0x40u) != 0u) {
        uart0_puts("set");
    } else {
        uart0_puts("CLEAR");
    }
    uart0_puts(" cptr_el2=");       smp_put_hex(r->e_cptr_el2, 8);
    uart0_puts("/");                smp_put_hex(r->e_cptr_after, 8);
    uart0_puts(" cpacr_el1=");      smp_put_hex(r->e_cpacr_el1, 8);
    uart0_puts("/");                smp_put_hex(r->e_cpacr_after, 8);
    uart0_puts(" cnthctl=");        smp_put_hex(r->e_cnthctl_el2, 8);
    uart0_puts(" mdcr_el2=");       smp_put_hex(r->e_mdcr_el2, 8);
    uart0_puts(" cntfrq=");         smp_put_dec(r->e_cntfrq);
    uart0_puts(" fpcr=");           smp_put_hex(r->l_fpcr, 8);
    uart0_puts(fp_ok ? " fp=ok" : " fp=BAD");
    uart0_puts(join_ok ? " join=ok" : " join=BAD");
    uart0_puts(" sctlr_el1=");      smp_put_hex(r->l_sctlr_el1, 16);
    uart0_puts(" ttbr0=");          smp_put_hex(r->l_ttbr0, 16);
    uart0_puts(stk_ok ? " stk=ok" : " stk=BAD");
    uart0_puts(" sp=");             smp_put_hex(r->l_sp, 16);
    uart0_puts(" hyp=");
    uart0_puts("A");                                         /* H-A: it arrived (G1 is printed only then) */
    uart0_puts(el == 2u ? "B" : "-");                        /* H-B: at EL2 */
    uart0_puts(j.hyp_c ? "C" : "-");                         /* H-C */
    smp_put_fault_token(r);
    uart0_puts("\n");
}

/* G2: a core released that did not arrive within the timeout */
static void smp_print_timeout(unsigned n, const smp_rel_t *o)
{
    const smp_rec_t *r = &o->rec;

    smp_put_core(n);
    uart0_puts("no arrival timeout_ms=");  smp_put_dec(1000u / SMP_TIMEOUT_DIV);
    uart0_puts(" waited_us=");             smp_put_dec(smp_ticks_us(o->seen - o->t0, o->freq));
    uart0_puts(" spin=");                  smp_put_hex(o->spin_after, 16);
    uart0_puts(" estep=");                 smp_put_dec(r->e_step);
    uart0_puts(" lstep=");                 smp_put_dec(r->l_step);
    uart0_puts(" el=");                    smp_put_dec(r->e_curel >> 2);
    uart0_puts(" midr=");                  smp_put_hex(r->e_midr, 16);
    smp_put_fault_token(r);
    uart0_puts("\n");
}

#ifndef SMP_LONG_LINES
/* G6 (R0539, ADR-0078 D4): the one line of a nominal release - every core arrived at EL2 with fp, join and stack ok, no fault */
static void smp_print_compact(const smp_rel_t *o)
{
    unsigned n;

    uart0_puts("[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=");
    for (n = 1u; n <= SMP_NSEC; n++) {
        if (n != 1u) {
            uart0_puts("/");
        }
        smp_put_dec(smp_ticks_us(o[n].rec.l_arrival - o[n].t0, o[n].freq));
    }
    uart0_puts("\n");
}
#endif

/* ---- the public functions -------------------------------------------------------------------------------- */

void smp_rpi4_core0_vectors(void)
{
    smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1);
    /* R0539 (ADR-0078 D3): the on-silicon proof of boot.S's FP/SIMD enable, with the vectors now installed: an FP-register
     * access traps (EC 0x07) unless CPTR_EL2.TFP and CPACR_EL1.FPEN are both open, and a trap here is a named FATAL line. */
    (void)smp_rd_fpcr();         /* a trap here is the FATAL line and a halt: every line after it, G6's core0-fp=ok included, is the proof */
}

void smp_rpi4_release_all(void)
{
    uint64_t sctlr, freq;
    smp_rel_t o[SMP_NSEC + 1] = { { 0 } };                   /* index = core number: the report waits for all three (ADR-0078 D4) */
    uint64_t canary[SMP_NSEC + 1] = { 0 };
    int nominal = 1;
    unsigned n;

    if (g_smp.released) {
        uart0_puts("[SMP] refused: already-released\n");
        return;
    }
    sctlr = smp_rd_sysreg(SMP_SR_SCTLR_EL1);
    if ((sctlr & 5u) != 5u) {                                /* M | C: mmu_enable must have run (I2) */
        uart0_puts("[SMP] refused: mmu-off sctlr_el1=");
        smp_put_hex(sctlr, 16);
        uart0_puts("\n");
        return;
    }
    g_smp.released = 1;
    for (n = 1u; n <= SMP_NSEC; n++) {
        smp_wr64(SMP_STACK_BASE(n), SMP_CANARY);             /* canaries first */
    }
    g_smp.ttbr0 = smp_rd_sysreg(SMP_SR_TTBR0_EL1);           /* D4: core 0's LIVE registers, published once */
    smp_wr64((uintptr_t)&g_smp_param.ttbr0, g_smp.ttbr0);
    smp_wr64((uintptr_t)&g_smp_param.mair, smp_rd_sysreg(SMP_SR_MAIR_EL1));
    smp_wr64((uintptr_t)&g_smp_param.tcr, smp_rd_sysreg(SMP_SR_TCR_EL1));
    smp_dc_cvac((uintptr_t)&g_smp_param);
    smp_dsb_sy();
    freq = smp_freq();                                       /* CNTFRQ_EL0, once: the timeout and the us figures */
    for (n = 1u; n <= SMP_NSEC; n++) {
        smp_release_core(n, freq, &o[n]);
        g_smp.result[n] = o[n].result;
        if (o[n].result == SMP_R_SPIN_NONZERO) {
            continue;
        }
        smp_latch_from_rec(n, &o[n].rec);
        if (o[n].result == SMP_R_ARRIVED) {
            g_smp.arrived[n] = 1;
            canary[n] = smp_fetch(SMP_STACK_BASE(n));
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {
        nominal = nominal && smp_nominal(n, &o[n], canary[n]);
    }
#ifndef SMP_LONG_LINES
    if (nominal) {
        smp_print_compact(o);
        return;
    }
#else
    (void)nominal;                                           /* the research images always print the detail */
#endif
    for (n = 1u; n <= SMP_NSEC; n++) {
        if (o[n].result == SMP_R_SPIN_NONZERO) {             /* G3 */
            smp_put_core(n);
            uart0_puts("not released spin=");
            smp_put_hex(o[n].spin, 16);
            uart0_puts("\n");
        } else if (o[n].result == SMP_R_ARRIVED) {
            smp_print_arrived(n, &o[n], canary[n]);
        } else {
            smp_print_timeout(n, &o[n]);
        }
    }
}

void smp_rpi4_status_field(void)
{
    unsigned n, count = 0u;

    for (n = 1u; n <= SMP_NSEC; n++) {
        uint64_t st, ev, lv;

        if (g_smp.result[n] == SMP_R_NONE || g_smp.result[n] == SMP_R_SPIN_NONZERO) {
            continue;                                        /* not tried */
        }
        st = smp_fetch(SMP_REC_LATE(n) + SMP_L_STATE);
        ev = smp_fetch(SMP_REC_EARLY(n) + SMP_E_F_VALID);
        lv = smp_fetch(SMP_REC_LATE(n) + SMP_L_F_VALID);
        if (st != 0u) {
            g_smp.arrived[n] = 1;                            /* monotone: a late arrival counts from now on */
        }
        if (!g_smp.fault[n].valid) {
            if (ev != 0u) {
                const uintptr_t e = SMP_REC_EARLY(n);
                smp_latch_fault(n, 0, smp_fetch(e + SMP_E_F_VEC), smp_fetch(e + SMP_E_F_ESR), smp_fetch(e + SMP_E_F_ELR),
                                smp_fetch(e + SMP_E_F_FAR), smp_fetch(e + SMP_E_F_SPSR), smp_fetch(e + SMP_E_F_CUREL));
            } else if (lv != 0u || st == SMP_ST_FAULT) {
                const uintptr_t l = SMP_REC_LATE(n);
                smp_latch_fault(n, 1, smp_fetch(l + SMP_L_F_VEC), smp_fetch(l + SMP_L_F_ESR), smp_fetch(l + SMP_L_F_ELR),
                                smp_fetch(l + SMP_L_F_FAR), smp_fetch(l + SMP_L_F_SPSR), smp_fetch(l + SMP_L_F_CUREL));
            }
        }
        if (smp_fetch(SMP_STACK_BASE(n)) != SMP_CANARY) {
            g_smp.canary_bad[n] = 1;                         /* latched */
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {
        count += g_smp.arrived[n] ? 1u : 0u;
    }
    uart0_puts(" smp=");
    smp_put_dec(count);
    uart0_puts("/3 wk=");
    for (n = 1u; n <= SMP_NSEC; n++) {
        if (n != 1u) {
            uart0_puts("/");
        }
        if (g_smp.arrived[n]) {
            smp_put_dec(smp_fetch(SMP_REC_LATE(n) + SMP_L_WAKES));
        } else {
            uart0_puts("-");
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {                       /* W1, latched: on every line from then on */
        const smp_fault_t *f = &g_smp.fault[n];

        if (!f->valid) {
            continue;
        }
        uart0_puts(" WARNING smp: core ");
        smp_put_dec(n);
        uart0_puts(" fault esr=");  smp_put_hex(f->esr, 8);
        uart0_puts(" elr=");        smp_put_hex(f->elr, 16);
        uart0_puts(" far=");        smp_put_hex(f->far_, 16);
        uart0_puts(" el=");         smp_put_dec(f->el);
        uart0_puts(" vec=");        smp_put_dec(f->vec);
        uart0_puts(" benchmark=void");
    }
    for (n = 1u; n <= SMP_NSEC; n++) {                       /* W2, latched */
        if (!g_smp.canary_bad[n]) {
            continue;
        }
        uart0_puts(" WARNING smp: core ");
        smp_put_dec(n);
        uart0_puts(" stack canary overwritten benchmark=void");
    }
}

#ifdef AMINDS_SMP_BARRIER
/* R0536 (ADR-0075 D6): the workers the barrier may use - arrived, no latched fault, stack canary intact. Core 0 only. */
unsigned smp_rpi4_usable_mask(void)
{
    unsigned n, m = 0u;

    for (n = 1u; n <= SMP_NSEC; n++) {
        if (g_smp.arrived[n] && !g_smp.fault[n].valid && !g_smp.canary_bad[n] && smp_fetch(SMP_STACK_BASE(n)) == SMP_CANARY) {
            m |= 1u << (n - 1u);
        }
    }
    return m;
}

#endif
void smp_core0_fatal(uint64_t esr, uint64_t elr, uint64_t far_, uint64_t spsr, uint64_t vec)
{
    const uint64_t ec = (esr >> 26) & 0x3Fu;
    const char *nm = smp_ec_name(ec);

    uart0_puts("\n[SMP] FATAL core 0 el=1 vec=");
    smp_put_dec(vec);
    uart0_puts(" esr=");  smp_put_hex(esr, 8);
    uart0_puts(" elr=");  smp_put_hex(elr, 16);
    uart0_puts(" far=");  smp_put_hex(far_, 16);
    uart0_puts(" spsr="); smp_put_hex(spsr, 16);
    uart0_puts(" ec=");
    if (nm != NULL) {
        uart0_puts(nm);
    } else {
        smp_put_hex(ec, 2);
    }
    uart0_puts(" halted\n");
    uart0_tx_flush();
    smp_halt_forever();
}
