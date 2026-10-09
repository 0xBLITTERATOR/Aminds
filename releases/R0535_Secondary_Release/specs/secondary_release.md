# R0535 — Secondary Release: specification (Gate 1), revision 1

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; rule 13: Gates 0, 1 and 5 stay on Sonnet in an escalated release; Gate 0 ran on Opus, a recorded rule-14 deviation). **Status: Gate 1 DONE 2026-10-09, revision 1; awaiting the blind Gate 2 (Opus) and Francesco's ratification of ADR-0074.** Documents only: no `src/`, `include/`, `tests/`, `tools/`, ADR (outside the release folder), Manifest or Roadmap edit; `reference/` untouched; nothing run on the board; nothing committed. **No `src/` code is written before ADR-0074 is ratified** (§6.3).

Authority order while the release is open (Manifest §11.1): Manifest → the Release Document → this specification and `docs/adr_0074.md` → the checks → the implementation. Evidence: `docs/gate0_research.md` (cited **G0 §n**), `docs/adr_0074.md` (cited **ADR D*n***), `docs/sources/` (`verify_quotes.sh`, 127 checks). Grades as in the ADR: **[read]**, **[inferred]**, **[hypothesis]**. The firmware stub is cited at `raspberrypi/tools` `fc0e73c1` and is hypothesis-grade until a released core is observed.

Francesco's answers of 2026-10-09 (his words, *"R0535: Q1 A (solo kernel speciali, FPU solo sui core rilasciati), Q2 sì, Q3 sì,4 sì, Q5 tieni, Q6 sì"*) fix: an OFF-default option `AMINDS_SMP` in special kernels only; FP/SIMD enabled **only on the released cores**; core 0 vectors with one `FATAL` line; the `[SMP]` lines, the status field and the WARNING; the deliberate-fault image; the probe fragment kept OFF; `SMPEN` set only if clear, by that one bit. They are decisions on Gate 0's questions, **not** a ratification of ADR-0074.

## 0. Where this specification differs from Gate 0's design, and why

Gate 0 is a research record; Gate 1 may revise a [proposal] with a reason. Each row is a change a reviewer should look at first.

| # | Gate 0 said | This specification | reason |
|---|---|---|---|
| G1-1 | `boot.S` gains core 0's FP enable inside the option (`R0535_Secondary_Release.md`, "Affected subsystems"; G0 §4.6) | **`boot.S` has no diff.** Core 0's `CPACR_EL1`/`CPTR_EL2` are not touched | Francesco's Q1: "FPU solo sui core rilasciati" |
| G1-2 | the shared `MAIR`/`TCR` constants move to a header both `mmu.c` and the `.S` include (G0 §4.5) | the secondary reads `TTBR0_EL1`, `MAIR_EL1`, `TCR_EL1` from `g_smp_param`, filled by core 0 from its own live registers; **`mmu.c`/`mmu.h` have no diff** | `g_level1` is `static`; `TTBR0` cannot be had otherwise; a copy of core 0's registers cannot disagree with core 0 (ADR D4) |
| G1-3 | `CPACR_EL1.FPEN` written at EL1 after the drop (G0 §4.6) | written **at EL2, before the drop** | the EL1 write is trapped by `CPTR_EL2.TCPAC` (`ddi0487_md_cpacr_el1_msr.txt`, new excerpt), unobserved on cores 1–3 (ADR D5.2) |
| G1-4 | C is allowed on a secondary after the join (G0 §4.1) | **assembly only, entry to idle**; no `bl`/`blr` | the report needs none; "the call graph is empty" is checkable (ADR D8.1) |
| G1-5 | arrival flag by store-release / load-acquire (G0 §3.5) | `dsb sy` before the flag store; core 0 reads by `civac`+`dsb sy`+load | `LDAR`/`STLR` definitions not extracted; the DSB text is [read] (ADR D7.4) |
| G1-6 | a secondary reports `fpcr` after the join | the proof `mrs fpcr` runs **before** the join, at EL1, so a trap is recorded by the early slot; its value is stored after the join | a trap must be named even if the join is what is wrong |
| G1-7 | (not in G0) | **a stack proof**: `stp`/`ldp` a pattern through `SP_EL1` after the join, recorded as `stk=` | "per-core stacks" is an objective of the release; without a use the stack would be unexercised |
| G1-8 | (not in G0) | a **wake counter** per core in its own line; `wk=` in the status field | makes "idle" an observation (P5) |
| G1-9 | (not in G0) | **`tests/check_pmu_confinement.sh` fails** on `smp_entry.S` (it names `mdcr_el2`; measured on a scratch assembly of the listing in §2.4: 4 code references after comment stripping) → its allow-list gains the file (ADR A-Q1) | a finding, not a choice; the alternative (hiding the register) is a hack |
| G1-10 | 12 structural rules, 16 mutants (G0 §7.1) | 25 rules, 37 mutants (§5) | the design changed shape (G1-1…G1-8) |

## 1. What is being built, and the invariants it must keep

When `AMINDS_SMP` is ON (default OFF), core 0 — **after `mmu_enable`, never before** — releases cores 1, 2, 3 from the firmware's spin table into project code, one at a time. Each secondary, in assembly, configures its own EL2 state, drops to EL1, joins core 0's translation tables, proves FP/SIMD and its stack, writes a record of everything it read and wrote, and idles in `wfe`. Core 0 reads the records and prints them; it also gets exception vectors with a named `FATAL` stop. The same code with `AMINDS_SMP_FAULT_TEST` also makes core 2 and core 3 fault on purpose. **Nothing the machine computes changes.**

**Invariants** (each is checked, §5; ADR-0074 is the reasoning):

- **I1 — nothing shipped changes.** With `AMINDS_SMP` OFF every configuration's `kernel8.img` and `.elf` are byte-identical to the base's, **for the configurations the hashes cover** (plain and Kickstart bench, §5.1); for the others `boot.S` (no diff at all) and the generated build files are checked. `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt` have no diff.
- **I2 — `mmu_enable` precedes the first release and never runs again.** The release function refuses unless `SCTLR_EL1.M` and `.C` are 1 and refuses a second call; no secondary can reach `mmu_enable`, `build_tables`, a set/way instruction.
- **I3 — one writer, one attribute per line.** Early area: the secondary, MMU off, Device stores. Late area: the secondary, after the join, cacheable. `g_smp_param`: core 0 (cacheable, then cleaned). Core 0 never writes a record line after the `.bss` clear.
- **I4 — every core-0 load of a record or spin word is `dc civac`, `dsb sy`, load** — through the single function `smp_fetch`.
- **I5 — core 0 never hangs on a secondary.** The wait is bounded (`CNTFRQ/100` ticks, 10 ms); a failure is a printed line with the secondary's last step.
- **I6 — secondaries never print, never `sev`, never touch the UART, the PMU globals or `.bss`, never call anything.**
- **I7 — FP/SIMD is enabled on cores 1–3 only.** `-mgeneral-regs-only` stays; the image contains no FP/SIMD instruction.
- **I8 — no machine header.** The new files include no `aminds/` header.
- **I9 — a failure names itself.** Every EL2/EL1 step of a secondary writes its number first; every vector records ESR/ELR/FAR/SPSR/slot/EL.
- **I10 — the test code is absent unless asked for.** The `hvc` and the bad load exist only under `AMINDS_SMP_FAULT_TEST`.

---

## 2. The code change

### 2.1 Files

| file | change | note |
|---|---|---|
| `src/hal/rpi4/smp_layout.h` | **new** | plain `#define`s shared by C and assembly (§2.2) |
| `src/hal/rpi4/smp_rpi4.h` | **new** | record and parameter types with `_Static_assert`s on every offset; the four public functions (§2.3) |
| `src/hal/rpi4/smp_rpi4.c` | **new** | core 0's side: seams, `smp_fetch`, release, snapshot, classify, formatting, status field, `FATAL`, the storage (§2.5) |
| `src/hal/rpi4/smp_entry.S` | **new** | the secondaries' entire code, both vector tables, the fault handlers, core 0's fault trampoline (§2.4) |
| `src/hal/rpi4/main.c` | edit | five small edits (§2.6) |
| `src/hal/rpi4/CMakeLists.txt` | edit | two options, one refusal, sources with `-fno-lto` (§2.7) |
| `CMakeLists.txt` (root) | edit | register the structural check and the unit test beside R0534's (`:3617-3618`, `:4197-4200`) |
| `tests/check_pmu_confinement.sh` | edit | `ALLOWED` gains `src/hal/rpi4/smp_entry.S` (ADR A-Q1) |
| `tools/check_rpi4_driver_syntax.sh` | edit | three more `-fsyntax-only` passes (§2.8) |
| `tools/check_rpi4_boot_image.sh` | edit | **comment only** (the stated premise at `:100`, `:108`; ADR D5.5) |
| `tests/check_smp_release.sh` | **new** | the structural check (§5.2) |
| `releases/R0535_Secondary_Release/tests/host/` | **new** | unit test, goldens, identity script, mutation runner, grammar check, untouched-set (§5) |
| `releases/R0535_Secondary_Release/tests/target/` | **new** | the three captures (§6) |

**Not edited:** `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `substrate_probe.*`, `src/machine/`, `src/hal/*.c` outside `rpi4/`, `include/aminds/`, `reference/`. `tests/check_substrate_probe.sh` and its baseline are not edited and must still pass.

### 2.2 `smp_layout.h` (normative; every number has its reason in the comment or in the ADR)

```c
/*
 * smp_layout.h -- R0535 (ADR-0074). The numbers the assembly (smp_entry.S) and the C
 * (smp_rpi4.c) share, as plain macros: no C declaration, so assembly may include it.
 */
#ifndef AMINDS_HAL_RPI4_SMP_LAYOUT_H
#define AMINDS_HAL_RPI4_SMP_LAYOUT_H

#define SMP_NSEC            3          /* cores 1..3: record index = core - 1 */
#define SMP_REC_SHIFT       9
#define SMP_REC_SIZE        512        /* 1 << SMP_REC_SHIFT */
#define SMP_LATE_OFF        0x100      /* the late area's offset inside a record */
#define SMP_STACK_SHIFT     14
#define SMP_STACK_SIZE      16384      /* 1 << SMP_STACK_SHIFT, = link.ld:93 */
#define SMP_C0_FATAL_STACK_SIZE 4096

#define SMP_SPIN_BASE       0xD8       /* spin_cpu0; core n waits at +8*n (armstub8.S:176-193) */
#define SMP_TIMEOUT_DIV     100        /* 10 ms = CNTFRQ / 100 */
#define SMP_FREQ_DEFAULT    54000000   /* V3b: the board's CNTFRQ */
#define SMP_FAULT_DELAY_S   2          /* AMINDS_SMP_FAULT_TEST only */

/* L_STATE values */
#define SMP_ST_NONE         0
#define SMP_ST_JOINED       1
#define SMP_ST_FAULT        2

#define SMP_CANARY          0x53544B43414E4152ull   /* "STKCANAR": the stack's lowest 8 bytes */
#define SMP_STK_PATTERN     0xA55AA55AA55AA55Aull   /* the stack proof's pattern */

/* values the secondary writes, taken from the core-0 path they must equal */
#define SMP_SCTLR_EL1_INIT  0x30D00800 /* boot.S:106 */
#define SMP_SPSR_EL1H       0x3C5      /* boot.S:110: EL1h, DAIF masked */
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

#endif
```

Notes. **`SMP_E_*`/`SMP_L_*` are the record's layout and the only copy**: the C struct (§2.3) is checked against them by `_Static_assert`, the assembly uses them directly. **Alignment:** `g_smp_rec` is 256-aligned, so the early area (offsets `0x00–0xFF`) and the late area (`0x100–0x1FF`) are four whole 64-byte lines each, and no line is shared between cores or between the two areas. The late area's lines: line 0 (`state`, `arrival`, `fpcr`, …), line 1 (`wakes` alone, so a wake store never contends with core 0's polling of `state`), line 2 (the fault slot), line 3 (`sp`). **The Cortex-A72's cache line is 64 bytes** (R0534 V10: "64-byte lines") [read]; the B2.11 granule is not narrower than a line [inferred].

### 2.3 `smp_rpi4.h`

```c
/*
 * smp_rpi4.h -- R0535 (ADR-0074, specs/secondary_release.md 2.3). Includes <stdint.h>, <stddef.h> and
 * smp_layout.h only: no machine header (invariant I8).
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

extern void smp_secondary_entry(void);                   /* smp_entry.S; its address goes into the spin word */
extern char smp_vectors_el1[], smp_vectors_el2[];        /* smp_entry.S, 2 KiB aligned                       */
extern smp_rec_t   g_smp_rec[SMP_NSEC];                  /* smp_rpi4.c, aligned(256)                         */
extern smp_param_t g_smp_param;                          /* aligned(64)                                      */
extern uint8_t     g_smp_stack[SMP_NSEC][SMP_STACK_SIZE];         /* aligned(64)                             */
extern uint8_t     g_smp_c0_fatal_stack[SMP_C0_FATAL_STACK_SIZE]; /* aligned(16)                             */

#endif
```

The header also declares the four public functions and the symbols the assembly and the C share (nothing else is exported). The arrays are **non-`static`** (the assembly names them), defined in `smp_rpi4.c` (a `-fno-lto` unit, so the symbols exist for the link). They are in `.bss`, which `boot.S`'s `at_el1` clears with the MMU off **before** `kernel_main` (`boot.S:131-138`) and before any release.

### 2.4 `smp_entry.S` (normative listing)

The structural checks (R4, R6, R9–R15, R19, R21, R22) are written against these shapes; Gate 3 may add comments, labels and blank lines and may rename nothing a check names, and may not change an order, a base register or a value. The listing was **assembled for this Gate** with `aarch64-none-elf-gcc -c -mcpu=cortex-a72 -mgeneral-regs-only` (with and without `-DAMINDS_SMP_FAULT_TEST`), linked against stub definitions of the five external symbols, disassembled, and passed through the boot-image check's FP/SIMD scan (no hit); the sections measure 5,140 bytes of text (`.text.smp` 1,044; `.text.smp_vec` 4,096 = two tables of 2 KiB), and the vector slots sit at `+0x80·k` in both tables. **Comments use `/* */` only** (the guard `check_pmu_confinement.sh` strips `//` and `/* */`; a `#` or `@` comment would not be stripped and would be read as code).

```asm
/*
 * smp_entry.S -- R0535 (ADR-0074, specs/secondary_release.md 2.3). Only with AMINDS_SMP=ON.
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
    movz    x0, #0x0800
    movk    x0, #0x30D0, lsl #16             /* SMP_SCTLR_EL1_INIT = 0x30D00800 */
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
    movz    x2, #0xA55A
    movk    x2, #0xA55A, lsl #16
    movk    x2, #0xA55A, lsl #32
    movk    x2, #0xA55A, lsl #48             /* SMP_STK_PATTERN */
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
    wfe
    ldr     x0, [x26, #SMP_L_WAKES]
    add     x0, x0, #1
    str     x0, [x26, #SMP_L_WAKES]
    b       smp_idle

smp_park:
smp_halt:
    wfe
    b       smp_halt

/* ------------------------------------------------------------------ the vectors */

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
```

Reading notes (the reasoning is in the ADR; these are the points a Gate 2 reader checks first):

- **Registers across the sequence:** `x20` = this core's record (early area), `x21` = n, `x22` = n−1, `x23` = `x0` at entry, `x24` = `CPUECTLR_EL1` as found, `x25` = `FPCR` (the proof), `x26` = the late area. None is caller-saved by anyone: nothing calls the secondary and it calls nothing.
- **Step markers:** steps 1–18 are Device stores to `SMP_E_STEP`; steps 19–21 are cacheable stores to `SMP_L_STEP`. A core that stopped has `E_STEP` = k (k ≤ 18) or `L_STEP` ≥ 19; the early marker is **not** touched after step 18 (I3).
- **`STEP_E 18` is the last store through `x20`**; the `msr sctlr_el1` that follows is the join. After `smp_joined:` every store and load of the record uses `x26`, and the stack uses `sp`.
- **The fault handlers** read `MPIDR`, compute the record from `x0`, read the four syndrome registers, store, `dsb sy`, store `valid` **last**, `dsb sy`, halt (late path: then `state` ← FAULT, `dsb sy`). They use `x0`–`x7` and `x15` and **no stack**.
- **`smp_core0_fault`** is the only code with `mov sp` and the only `bl` in the file.
- **The test path** (`#ifdef AMINDS_SMP_FAULT_TEST`): `0x10_0000_0000` is `movz x1, #0x10, lsl #32`; the core waits 2 s on `CNTPCT_EL0` first (`CNTFRQ << 1`, valid because `SMP_FAULT_DELAY_S` is 2; a different delay is a different, reviewed edit).

### 2.5 `smp_rpi4.c` — core 0's side

Includes: `<stdint.h>`, `<stddef.h>`, `"uart0.h"`, `"smp_layout.h"`, `"smp_rpi4.h"`. Nothing else (I8). Compiled `-fno-lto` (§2.7). Defines the four arrays of §2.3 and the private state below.

**Seams** (R0534's pattern: all hardware access in one block, `#ifndef SMP_HOST_SEAM … #endif`; the host test defines `SMP_HOST_SEAM` and supplies these with an event log):

```c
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
static inline uint64_t smp_rd64(uintptr_t a)              { uint64_t v; __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     smp_wr64(uintptr_t a, uint64_t v)  { __asm__ volatile("str %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline void     smp_dc_civac(uintptr_t a)          { __asm__ volatile("dc civac, %0" :: "r"(a) : "memory"); }
static inline void     smp_dc_cvac(uintptr_t a)           { __asm__ volatile("dc cvac, %0"  :: "r"(a) : "memory"); }
static inline void     smp_dsb_sy(void)                   { __asm__ volatile("dsb sy" ::: "memory"); }
static inline void     smp_sev(void)                      { __asm__ volatile("sev" ::: "memory"); }
static inline void     smp_wr_vbar_el1(uint64_t v)        { __asm__ volatile("msr vbar_el1, %0\n\tisb" :: "r"(v) : "memory"); }
static inline uintptr_t smp_entry_addr(void)              { return (uintptr_t)smp_secondary_entry; }
static inline void     smp_halt_forever(void)             { for (;;) { __asm__ volatile("wfe"); } }
#endif
```
(`SMP_SR_*` are four small integers in `smp_rpi4.h`; they are not hardware encodings.) `smp_rd64`/`smp_wr64` are inline assembly, never a C dereference (address `0xE0` is read; a constant-address dereference is undefined behaviour an optimiser may rewrite — R0534's reasoning).

**The read protocol (I4), the only caller of `smp_rd64`:**

```c
static uint64_t smp_fetch(uintptr_t a) { smp_dc_civac(a); smp_dsb_sy(); return smp_rd64(a); }
```

**Addresses:** `SMP_SPIN_WORD(n)` = `SMP_SPIN_BASE + 8*n`; `SMP_REC_EARLY(n)` = `(uintptr_t)&g_smp_rec[(n)-1]`; `SMP_REC_LATE(n)` = `SMP_REC_EARLY(n) + SMP_LATE_OFF`; `SMP_STACK_BASE(n)` = `(uintptr_t)g_smp_stack[(n)-1]`; field address = base + the `SMP_E_*`/`SMP_L_*` offset.

**Private state (core 0 only, plain statics):**

```c
typedef enum { SMP_R_NONE = 0, SMP_R_SPIN_NONZERO, SMP_R_ARRIVED, SMP_R_TIMEOUT } smp_result_t;
typedef struct { int valid; int late; uint64_t esr, elr, far_, spsr, vec, el; } smp_fault_t;   /* latched */
static struct { int released; smp_result_t result[SMP_NSEC + 1]; int arrived[SMP_NSEC + 1];
                smp_fault_t fault[SMP_NSEC + 1]; int canary_bad[SMP_NSEC + 1]; } g_smp;     /* index = core number */
```

**`smp_snapshot(n, smp_rec_t *r)`** fills `*r` by `smp_fetch` of **exactly the named fields** of the early and late areas (not the spare words) — the read-set is a golden (T18).

**`smp_release_core(n)`** (returns the result, the snapshot, the timing; prints nothing):

```
w   = SMP_SPIN_WORD(n)
spin = smp_fetch(w)
if spin != 0:                      result = SPIN_NONZERO; return          /* no store, no sev */
t0  = smp_rd_counter()
smp_wr64(w, smp_entry_addr())
smp_dc_cvac(w)
smp_dsb_sy()
smp_sev()
for (;;):
    if smp_fetch(SMP_REC_LATE(n) + SMP_L_STATE) != 0:  result = ARRIVED;  break
    now = smp_rd_counter()
    if now - t0 >= tmo:                                   result = TIMEOUT;  break      /* tmo = freq / SMP_TIMEOUT_DIV */
seen = now (read after the break condition)
smp_snapshot(n, &rec)
spin_after = smp_fetch(w)           /* reported on a timeout */
```
`freq` is `smp_rd_freq()` or `SMP_FREQ_DEFAULT` if 0; `tmo = freq / SMP_TIMEOUT_DIV` (10 ms at 54 MHz = 540,000 ticks).

**`smp_rpi4_release_all()`:**

```
if g_smp.released:                         print "[SMP] refused: already-released";  return
sctlr = smp_rd_sysreg(SMP_SR_SCTLR_EL1)
if (sctlr & 5) != 5:                       print "[SMP] refused: mmu-off sctlr_el1=<H16 sctlr>";  return     /* M | C */
g_smp.released = 1
for n in 1..3:  smp_wr64(SMP_STACK_BASE(n), SMP_CANARY)                       /* canaries first */
smp_wr64(&g_smp_param.ttbr0, smp_rd_sysreg(SMP_SR_TTBR0_EL1));  .mair ... SMP_SR_MAIR_EL1;  .tcr ... SMP_SR_TCR_EL1
smp_dc_cvac((uintptr_t)&g_smp_param);  smp_dsb_sy()                           /* published once */
for n in 1..3:  r = smp_release_core(n);  latch the result, arrival and any fault;  print its [SMP] line (grammar §3)
```
**One writer to shared memory:** every store in the unit is `smp_wr64` and its first argument is one of: a spin word, a `g_smp_param` field, a stack-base canary (R16).

**Classification** (a pure function of the snapshot; all the letters and `ok/BAD` tokens are decided here, and unit-tested):

- `arr_us` = `(l_arrival − t0) · 1,000,000 / freq`; `seen_us` = `(seen − t0) · 1,000,000 / freq`; `waited_us` the same for the timeout.
- `el` (G1 line) = `e_curel >> 2`.
- `smpen` = `found` if `e_cpuectlr0` bit 6 is set; `set` if clear and `e_cpuectlr1` bit 6 is set; `CLEAR` otherwise.
- `fp=ok` ⇔ `l_fp_ok == 1` **and** `((e_cpacr_after >> 20) & 3) == 3` **and** `(e_cptr_after & (1<<10)) == 0`; else `BAD`.
- `join=ok` ⇔ `(l_sctlr_el1 & SMP_SCTLR_MCI) == SMP_SCTLR_MCI` **and** `l_ttbr0 == g_smp_param.ttbr0` (the value core 0 published, kept in a private copy); else `BAD`.
- `stk=ok` ⇔ `l_stk_ok == 1` **and** `l_sp == SMP_STACK_BASE(n) + SMP_STACK_SIZE` **and** the canary (fetched) is intact; else `BAD`.
- `hyp=` three characters: `A` if arrived else `-`; `B` if `el == 2` else `-`; `C` if `(e_sctlr_el2 & 0x1005) == 0` **and** `e_daif == 0x3C0` else `-`. (H-A, H-B, H-C of G0 §3.4; H-D is unobservable per core.)
- `fault=` `none`, or `early:`/`late:` + `esr`, `elr`, `far`, `el`, `vec` of the slot: **early if `e_f_valid` ≠ 0, else late if `l_f_valid` ≠ 0 or `l_state == SMP_ST_FAULT`.** A fault in the snapshot is **latched** into `g_smp.fault[n]` (first one wins).
- Not arrived: `estep` = `e_step`, `lstep` = `l_step`, `el` = `e_curel >> 2` (0 if the step never ran), `midr` = `e_midr`.

**`smp_rpi4_status_field()`** (called by `ks_on_status`, core 0, once per 5 s line): for each core that was tried (`result` ≠ NONE and ≠ SPIN_NONZERO) fetch `l_state`, `e_f_valid`, `l_f_valid` (and, if a fault is newly seen and not latched, its six words), and the canary; `arrived[n]` becomes 1 if `l_state != 0` (**monotone**: a core that timed out and arrives later is counted from then on); latch faults and a bad canary. Print: `" smp="` arrived-count `"/3 wk="` then for n = 1..3 `l_wakes` (fetched) or `-` if not arrived, separated by `/`; then for n = 1..3 each latched fault ` WARNING smp: core n fault esr=… elr=… far=… el=… vec=… benchmark=void`, then each latched bad canary ` WARNING smp: core n stack canary overwritten benchmark=void`. **The WARNING repeats on every call** (latched; the record is not needed again).

**`smp_rpi4_core0_vectors()`:** `smp_wr_vbar_el1((uint64_t)(uintptr_t)smp_vectors_el1)`.

**`smp_core0_fatal(...)`:** prints (G5) `\n[SMP] FATAL core 0 el=1 vec=<v> esr=<H8> elr=<H16> far=<H16> spsr=<H16> ec=<name> halted\n`, `uart0_tx_flush()`, `smp_halt_forever()`. `el` is 1 (the handler is the EL1 table). `ec` = the table below, from `(esr >> 26) & 0x3F`.

| EC | name | EC | name |
|---|---|---|---|
| `0x00` | `unknown` | `0x22` | `pc-align` |
| `0x07` | `fp-simd-trap` | `0x24` | `dabt-lower` |
| `0x15` | `svc64` | `0x25` | `dabt-same` |
| `0x16` | `hvc64` | `0x26` | `sp-align` |
| `0x18` | `sysreg-trap` | `0x20` / `0x21` | `iabt-lower` / `iabt-same` |
| any other | printed as `0x` + two uppercase hex digits | | |

Every name's row is quoted in `docs/sources/ddi0487_md_esr_el1_ec.txt` or `ddi0487_md_esr_ec_rows.txt` (the pairing of value and meaning in the flattened table is by adjacency, graded [inferred], as in the ADR).

**Formatting helpers** (own, no `printf`): `H16` = `0x` + 16 uppercase hex digits, `H8` = `0x` + 8; decimals unpadded; the buffer is local to each helper call and handed to `uart0_puts`. The line is built from many `uart0_puts` calls (the ring is 4 KiB, `uart0.c:114-116`; the three boot lines are ≈ 1.7 KB, ≈ 0.15 s of UART time, and the print may stall through the ring exactly as the boot lines before it do).

### 2.6 `main.c` — five small edits

All are `#ifdef AMINDS_SMP`, except the fifth:

1. After `#include "am_pmu_rpi4.h"` (`main.c:21`): `#ifdef AMINDS_SMP` / `#include "smp_rpi4.h"` / `#endif`.
2. In `kernel_main`, **immediately before `mmu_enable();`** (`:2800`, after `marker("3 …")` at `:2798`): `smp_rpi4_core0_vectors();` — so a fault inside `mmu_enable` itself is caught and named.
3. Immediately after `marker("4 MMU and caches ENABLED - …");` (`:2809`) and before `marker("5 …")` (`:2811`): `smp_rpi4_release_all();`.
4. In `ks_on_status` (`:1997`), as the first statement after `(void)ctx;`: `smp_rpi4_status_field();` — so the field follows the `pmu:` field guest.c prints (`guest.c:1197`) and precedes ` fifo_empty_drains=`.
5. **R-PLAIN-WERROR (the trigger fires here):** `static void vs_status(void)` (`:1195`) becomes `static __attribute__((unused)) void vs_status(void)` with a one-line comment above it: `/* R-PLAIN-WERROR (R0535): unused without AMINDS_KICKSTART; no code change */`. Not under `#ifdef`: it is the same in every image and changes no instruction (the Kickstart image's bytes do not change; the plain image now builds without `-Wno-error=unused-function`).

Nothing else in `main.c` moves. In OFF images edits 1–4 vanish in the preprocessor; edit 5 is an attribute.

### 2.7 `src/hal/rpi4/CMakeLists.txt`

- **Options, beside the probe's (`:158` region, above the `_img_cfg` freeze at `add_compile_definitions(AMINDS_IMAGE_NAME…`):**

  ```cmake
  option(AMINDS_SMP "R0535 (ADR-0074): release cores 1-3 into an idle loop with their own stacks, vectors and FP/SIMD (OFF = byte-identical shipped images)" OFF)
  option(AMINDS_SMP_FAULT_TEST "R0535 (ADR-0074 D8.4): the sitting-only image in which core 2 makes a bad load and core 3 executes hvc (needs AMINDS_SMP)" OFF)
  if(AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SMP)
      message(FATAL_ERROR "R0535: AMINDS_SMP_FAULT_TEST=ON needs AMINDS_SMP=ON - the fault test lives in the secondary path (a stale option must not silently do nothing).")
  endif()
  if(AMINDS_SMP)
      add_compile_definitions(AMINDS_SMP=1)
      if(AMINDS_SMP_FAULT_TEST)
          add_compile_definitions(AMINDS_SMP_FAULT_TEST=1)
      endif()
  endif()
  message(STATUS "R0535 secondary release: ${AMINDS_SMP}, fault test: ${AMINDS_SMP_FAULT_TEST}")
  ```
- **The image configuration string** (beside `substrate-probe=on`): `if(AMINDS_SMP) string(APPEND _img_cfg " smp=on") if(AMINDS_SMP_FAULT_TEST) string(APPEND _img_cfg " smp-fault-test=on") endif() endif()` — **above the freeze**, so the banner says which image it is.
- **The hash-image refusal**, in the `AMINDS_BOARD_HASH` block next to the probe's: `if(AMINDS_SMP) message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image's capture is parsed by a tool (ADR-0070) and the [SMP] lines would corrupt it") endif()`.
- **The sources**, after `add_executable` and beside the probe's `if`: `if(AMINDS_SMP) target_sources(aminds_rpi4_boot PRIVATE smp_rpi4.c smp_entry.S) set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto") endif()` — with the comment the probe's has (why `-fno-lto`: R9-style object checks need real code).
- OFF: none of it is evaluated beyond the option declarations; no definition, no source, no banner text (I1).

### 2.8 Other edits

- `tests/check_pmu_confinement.sh:15`: `ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S"`. Nothing else in the script changes (ADR A-Q1).
- `tools/check_rpi4_driver_syntax.sh`: after the Kickstart pass (`:49-57`) three passes, flags as the existing ones: `main.c -DAMINDS_SMP=1`; `main.c -DAMINDS_KICKSTART=1 -DAMINDS_SMP=1`; `smp_rpi4.c` (with `-DAMINDS_SMP=1`). A comment names R0535 and says why (the option is OFF in every shipped image, so nothing else compiles the code).
- `tools/check_rpi4_boot_image.sh` (comment only, `:100` and `:108`): the premise is restated as "no FP/SIMD instruction may be in the image while `-mgeneral-regs-only` stays; in AMINDS_SMP images cores 1-3 enable FP/SIMD (ADR-0074 D5) and the image still contains none". The `[FAIL]` message's wording may change; no pattern, no logic.
- Root `CMakeLists.txt`: `add_test(NAME smp_release_check COMMAND bash …/tests/check_smp_release.sh)` and `add_test(NAME smp_release_unit COMMAND bash …/releases/R0535_Secondary_Release/tests/host/run_unit_tests.sh)` beside `:3617-3618`, and two echo + `bash` pairs in the `verify` custom target beside `:4197-4200`.

---

## 3. The output

### 3.1 Grammar (ON images only)

`H16` = `0x[0-9A-F]{16}`, `H8` = `0x[0-9A-F]{8}`, `D` = `[0-9]+`. Every line is one physical line ending `\n`. The regular expressions below are **the** grammar (`check_log_grammar.sh` embeds them verbatim; they were tested on this Gate, in a scratch script, against concrete lines of the shape of §3.2 with every placeholder filled):

```
G1 ^\[SMP\] core [123]: arrived arr_us=[0-9]+ seen_us=[0-9]+ el=[0-9]+ midr=0x[0-9A-F]{16} mpidr=0x[0-9A-F]{16} x0=0x[0-9A-F]{16} daif=0x[0-9A-F]{8} sctlr_el2=0x[0-9A-F]{16} hcr_el2=0x[0-9A-F]{16} actlr_el2=0x[0-9A-F]{16} cpuactlr=0x[0-9A-F]{16} cpuectlr=0x[0-9A-F]{16}/0x[0-9A-F]{16} smpen=(?:found|set|CLEAR) cptr_el2=0x[0-9A-F]{8}/0x[0-9A-F]{8} cpacr_el1=0x[0-9A-F]{8}/0x[0-9A-F]{8} cnthctl=0x[0-9A-F]{8} mdcr_el2=0x[0-9A-F]{8} cntfrq=[0-9]+ fpcr=0x[0-9A-F]{8} fp=(?:ok|BAD) join=(?:ok|BAD) sctlr_el1=0x[0-9A-F]{16} ttbr0=0x[0-9A-F]{16} stk=(?:ok|BAD) sp=0x[0-9A-F]{16} hyp=(?:A|-)(?:B|-)(?:C|-) fault=(?:none|(?:early|late):esr=0x[0-9A-F]{8},elr=0x[0-9A-F]{16},far=0x[0-9A-F]{16},el=[0-9]+,vec=[0-9]+)$
G2 ^\[SMP\] core [123]: no arrival timeout_ms=[0-9]+ waited_us=[0-9]+ spin=0x[0-9A-F]{16} estep=[0-9]+ lstep=[0-9]+ el=[0-9]+ midr=0x[0-9A-F]{16} fault=(?:none|(?:early|late):esr=0x[0-9A-F]{8},elr=0x[0-9A-F]{16},far=0x[0-9A-F]{16},el=[0-9]+,vec=[0-9]+)$
G3 ^\[SMP\] core [123]: not released spin=0x[0-9A-F]{16}$
G4 ^\[SMP\] refused: (?:mmu-off sctlr_el1=0x[0-9A-F]{16}|already-released)$
G5 ^\[SMP\] FATAL core 0 el=[0-9]+ vec=[0-9]+ esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} spsr=0x[0-9A-F]{16} ec=(?:[a-z0-9-]+|0x[0-9A-F]{2}) halted$
ST  smp=[0-3]/3 wk=(?:[0-9]+|-)/(?:[0-9]+|-)/(?:[0-9]+|-)
W1  WARNING smp: core [123] fault esr=0x[0-9A-F]{8} elr=0x[0-9A-F]{16} far=0x[0-9A-F]{16} el=[0-9]+ vec=[0-9]+ benchmark=void
W2  WARNING smp: core [123] stack canary overwritten benchmark=void
```

Where `G1` is the line of a core that arrived, `G2` of one that did not, `G3` of one that was not released (non-zero spin word), `G4` the refusal (printed *instead of* the three core lines), `G5` core 0's fatal stop; `ST` is the status field, `W1`/`W2` the warnings (each begins with a space and sits inside the status line, after the `pmu:` field and before ` fifo_empty_drains=`).

`fault=` in `G1`/`G2` is `none` or `early|late:esr=H8,elr=H16,far=H16,el=D,vec=D`; `vec` is the slot 0–15 (0 current EL/SP0 sync … 4 current EL/SPx sync … 8 lower EL AArch64 sync … 12 lower EL AArch32 sync, `+1` IRQ, `+2` FIQ, `+3` SError); `el` is the EL that **took** the exception.

**Capture-level grammar** (`check_log_grammar.sh`, run before any capture is committed, R0534 A9): every line beginning `[SMP] ` matches one of `G1`–`G5`; in an ON capture the banner (`=== Aminds IMAGE: … ===`) contains `smp=on`, in a K-OFF capture it does not and there is **no** `[SMP]` line, no ` smp=` field and no WARNING; the three core lines (`core 1`, `core 2`, `core 3`, in that order, each once) or one `G4` line follow marker 4 and precede marker 5; every `[R0449 KS]` status line of an ON capture contains exactly one `ST` and, after the first `W1`, every later status line contains it.

### 3.2 An example — a PREDICTION (shape only), not an output

```
[SMP] core 1: arrived arr_us=<~100> seen_us=<~100> el=2 midr=0x00000000410FD083 mpidr=0x0000000080000001 x0=0x0000000000000000 daif=0x000003C0 sctlr_el2=0x0000000030C50830 hcr_el2=0x0000000000000000 actlr_el2=0x0000000000000000 cpuactlr=0x0000000000000000 cpuectlr=0x0000000000000040/0x0000000000000040 smpen=found cptr_el2=0x000033FF/0x000033FF cpacr_el1=0x00000000/0x00300000 cnthctl=0x<?> mdcr_el2=0x<?> cntfrq=54000000 fpcr=0x00000000 fp=ok join=ok sctlr_el1=0x0000000030D01805 ttbr0=0x<g_level1> stk=ok sp=0x<stack top> hyp=ABC fault=none
```

(`<…>` are not predictable from the sources: `cnthctl` and `mdcr_el2` as found are unobserved on every core; `arr_us` is the sitting's measurement.) Each value that core 0 *did* observe at R0534 is the prediction under the stub hypothesis (`midr`, `sctlr_el2`, `hcr_el2`, `actlr_el2`, `cpuactlr`, `cpuectlr`, `cptr_el2`, `cpacr_el1`, `cntfrq`); the `/…` values are what core 1 should read back after its writes (FPEN `0b11` = `0x00300000`; TFP clear leaves `0x33FF`). `sctlr_el1=0x30D01805` is `0x30D00800 | 0x1005`. For the fault image, the lines of the boot are the same (the faults come 2 s later), and the status lines gain, e.g.:

```
 smp=3/3 wk=1/2/2 WARNING smp: core 2 fault esr=0x96000005 elr=0x<in smp_test_abort> far=0x0000001000000000 el=1 vec=4 benchmark=void WARNING smp: core 3 fault esr=0x5A000000 elr=0x<after hvc> far=0x<?> el=2 vec=8 benchmark=void
```

(`esr` 0x96000005 = EC `0x25`, IL, DFSC translation fault level 1 — the DFSC value is [inferred] from the architecture, its table not extracted; `0x5A000000` = EC `0x16`, IL, `imm16` 0. If `SCR_EL3.HCE` is 0 core 3 reads `esr=0x02000000 … el=1 vec=4` instead.)

### 3.3 The boot after the lines

Marker 5 and the rest of `kernel_main` are unchanged. The status line's other fields are untouched; ON images differ from OFF images in the three boot lines, the banner token and the field.

---

## 4. When something goes wrong

| what the capture shows | what it means | what follows |
|---|---|---|
| `G2` for all three, `estep=0`, `lstep=0`, `spin` = the entry address | nobody consumed the word: the cores are **not waiting on the spin table** (H-A false), or never reached the stub's loop (H-D) | **P1 fails**; stop at Gate 4; diagnosis = this line + the spin read-back; research the firmware (R0533 §2.1 hypotheses) |
| `G2`, `estep` = 1…18 | the core arrived and stopped at that step. 1: `VBAR_EL2` write; 2–6: a read trapped (`CPTR_EL3` / `ACTLR_EL3`); 7: the `CPUECTLR` write trapped or hung (`ACTLR_EL3.CPUECTLR` = 0); 8–11: an EL2 write; 12: the `CPACR_EL1` write (`CPTR_EL3.TCPAC`); 13–14: the drop; 15: the `fpcr` proof hung (`CPTR_EL3.TFP`); 16–18: the join | **P1 fails** for that core; the register row of the named step is a finding; Gate 3 does not "fix" a firmware fact — the step is made conditional or the design revised at a new Gate 2 |
| `G2` with `fault=early:…` | the core took an exception before the join; `vec`/`esr`/`el` say which | as above; the EL2 or EL1 vector worked |
| `G2`, `lstep` ≥ 19, `fault=late:…` or `none` | stopped after the join (cacheable) | as above |
| `G1` with `hyp=-BC`, `AB-`, … | arrival, but the stub hypothesis is wrong in one respect (B: not EL2; C: MMU/caches on or DAIF unmasked) | P2 finding; P1 requires `A` and `B`; `C` false is a finding, not a failure |
| `G1` with `fp=BAD` | the proof ran but `FPEN`/`TFP` did not read back as written, or the proof did not run | P1 fails for that core; (`l_fp_ok` is set only after `mrs fpcr` executed) |
| `G1` with `join=BAD` | `SCTLR_EL1` M/C/I not all set, or `TTBR0` differs from core 0's | P1 fails |
| `G1` with `stk=BAD` | the stack pattern did not round-trip, or `sp` is not this core's top, or the canary is gone | P1 fails; a stack or coherency finding |
| `G3` | the spin word was non-zero before the release | not released; **P1 fails**; a surprise about the firmware (R0534 V12 saw zero) |
| `G4` | the release was refused at run time (MMU/cache off, or twice) | an ordering defect in the build; never expected in a good image |
| `G5` | core 0 faulted (Q2): the board stopped | the line is the diagnosis; **a finding in any image**, the capture is kept |
| no `[SMP]` line at all after marker 4 in an ON capture | core 0 hung inside the release (a silent stall: the vectors would have printed a fault) | a defect; the last printed marker + the secondary-side evidence is nil: reproduce under the structural check; treat as a Gate 3 bug |
| boot 3 prints no WARNING | the fault path did not report (the handler, the latch, or the test did not run) | P4 fails; Gate 3 bug in the report path |
| `pmu=void` or `ratio` collapses in boot 2 | core 0 is disturbed by idle secondaries | P6 finding: recorded, bounded by the layout lottery; the substrate is not recommended as is |

---

## 5. Host-side validation (Gate 3 builds, Gate 4 runs)

### 5.1 I1 — shipped images byte-identical

`releases/R0535_Secondary_Release/tests/host/offbuild_identity.sh` (R0534's, adapted): *before any edit* (Gate 3's first step) build from the **base tree** (the commit Gate 3 starts from; at the time of writing `768b55ed`), with `AMINDS_IMAGE_NAME=r0535-identity` and fixed build directories `build-r0535-id-plain` / `build-r0535-id-ks`: the **plain** configuration with `-DCMAKE_C_FLAGS=-Wno-error=unused-function` (the waiver R-PLAIN-WERROR requires at the base) and the **Kickstart bench** configuration (`-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, **required**: a missing ROM fails the script, it does not skip), and record `sha256sum` and size of each `kernel8.img` and `.elf` in `baseline_hashes.txt`. After the edits rebuild both **in the same directories (removed first), the plain one without the waiver** (edit §2.6.5 makes it build), and require equality with the baseline. The other configurations are not hashed; `boot.S` has no diff at all (R8) and R7 below covers the generated build files. Require too that neither OFF configure's generated build files (`Makefile`, `*.make`, `*.cmake`, `CMakeCache.txt`, `build.ninja`, `*.txt`) name `smp_rpi4` or `smp_entry`. The equality is against the base **at the same image name** (the name is embedded). If the hashes differ, the first suspect is a `__LINE__`/`__FILE__` user: none exists in `src/hal/rpi4` at the base (`grep -rn "__LINE__\|__FILE__" src/hal/rpi4` is empty; `_Static_assert` strings are not lines), so a difference is a real difference.

### 5.2 The structural check, `tests/check_smp_release.sh`

Source-level on comment-stripped text and on `gcc -E -x assembler-with-cpp` output (the macro `AMINDS_SMP_FAULT_TEST` undefined and defined), plus object-level rules on `smp_rpi4.c.obj` (built `-fno-lto`) and on a K-SMP ELF, when the cross toolchain is present (**stated SKIP** if not, never a silent pass; R0534's convention); `SMP_ROOT` selects the tree (the mutation runner points it at a scratch copy). Rules, each a `[PASS]`/`[FAIL]` line:

| rule | statement |
|---|---|
| **R1** | `smp_rpi4.c/.h`, `smp_layout.h`, `smp_entry.S` include nothing under `aminds/` (text `aminds/` occurs nowhere in them); `smp_rpi4.c` includes only `<stdint.h>`, `<stddef.h>`, `"uart0.h"`, `"smp_layout.h"`, `"smp_rpi4.h"`; `smp_layout.h` includes nothing |
| **R2** | *(object)* in `smp_rpi4.c.obj` there is exactly one `sev`; the instruction before it is `dsb sy`; within the two before that is `dc cvac`; within the three before that is a `str` — in that order |
| **R3** | *(source)* `smp_rd64(` occurs exactly once outside the seam block, inside `smp_fetch`, whose body is `smp_dc_civac`, `smp_dsb_sy`, `smp_rd64` in that token order; *(object)* every `dc civac` is followed by `dsb sy` before the next `ldr` |
| **R4** | in `smp_entry.S` (preprocessed, both variants) the only `bl`/`blr`/`br` is one `bl smp_core0_fatal`, inside the region `smp_core0_fault:`…`smp_core0_fault_end:`; every `b`, `b.<cond>`, `cbz`, `cbnz`, `tbnz` target is a label defined in the file |
| **R5** | `dc isw`, `dc csw`, `dc cisw` occur in `src/hal/rpi4/` only in `mmu.c` |
| **R6** | *(object, ELF)* `smp_vectors_el1` and `smp_vectors_el2` are 2 KiB aligned; the `mov w15,#k` of slot k sits at table `+0x80·k` for k = 0…15 in both; the preprocessed source has exactly 16 `SMP_SLOT` expansions per table and the macro begins `.balign 0x80` |
| **R6b** | in the regions `smp_fault_el2`…`smp_fault_el1` and `smp_fault_el1`…`smp_core0_fault` no `sp`, `stp`, `ldp`; each ends in `b smp_halt`; each reads its own EL's `esr`, `elr`, `far`, `spsr`; the region `smp_core0_fault`…`_end` has `mov sp, x5` before the `bl` and no other use of `sp` |
| **R7** | in `kernel_main` (comments stripped) the calls appear, each exactly once and each under `#ifdef AMINDS_SMP`, in the order `marker("3` … `smp_rpi4_core0_vectors();` … `mmu_enable();` … `marker("4` … `smp_rpi4_release_all();` … `marker("5` |
| **R8** | `mmu.c`, `mmu.h`, `boot.S`, `link.ld`, `uart0.c`, `uart0.h` are byte-equal to the base (`git diff --quiet <base> -- …`, the base from `tests/host/base_commit.txt`); none of `MAIR_VALUE`, `TCR_VALUE`, `g_level1`, `build_tables`, `mmu_enable` occurs in the new files |
| **R9** | in `smp_entry.S`'s main path, from `smp_secondary_entry:` to `smp_joined:` every `str`/`ldr` base is `x20` (stores) or `x0` (the parameter loads) and none uses `x26`; from `smp_joined:` to `smp_idle` end every record access uses `x26` or `sp` and none uses `x20`; the `msr sctlr_el1` preceded by `orr x0, x0, x1` with `x1` = `SMP_SCTLR_MCI` is followed only by `isb` before `smp_joined:` |
| **R10** | in the main path before `eret`: exactly one `msr cpacr_el1`, preceded by `orr xN, xN, #(3 << 20)`; exactly one `msr cptr_el2`, preceded by `bic xN, xN, #(1 << 10)`; exactly one `mrs … fpcr`, after `smp_at_el1:`; no other write to `cpacr_el1`/`cptr_el2` anywhere in `src/hal/rpi4/` (so `boot.S` is not given one) |
| **R11** | exactly one `msr s3_1_c15_c2_1`, preceded in order by `tbnz xN, #6` (skipping it) and `orr xN, xN, #0x40`; no `mov xN, #0x40` |
| **R12** | exactly one `msr hcr_el2`, whose register was set by `mov xN, #0x80000000` on the previous instruction (not by any `mrs`); `bic …, #4` precedes `msr cnthctl_el2` and `msr cntkctl_el1`; `bic …, #(3 << 5)` precedes `msr mdcr_el2` |
| **R13** | `smp_entry.S` names none of `uart0`, `am_pmu`, `kernel_main`, `mmu_enable`, `build_tables`, `__bss_start`, `__bss_end`, `_stack_top` (no `.bss` clear, no UART, no PMU) |
| **R14** | from `smp_idle:` the loop is `wfe`, `ldr`, `add … #1`, `str`, `b smp_idle`; no `wfi`, no `sev` anywhere in the file |
| **R15** | `sev` occurs in the new files only in `smp_rpi4.c` (once); `hvc` and the `movz x1, #0x10, lsl #32` occur in `smp_entry.S` only between `#ifdef AMINDS_SMP_FAULT_TEST` and its `#endif` — the preprocessed file without the macro contains neither, and a K-SMP ELF (built without it) contains no `hvc` |
| **R16** | *(source)* every `smp_wr64(` call's first argument is `SMP_SPIN_WORD(`…, an `&g_smp_param.` field, or `SMP_STACK_BASE(`…; `g_smp_rec` occurs only in its definition and inside `SMP_REC_EARLY`; no `memset`/`memcpy`/assignment targets it |
| **R17** | the poll loop of `smp_release_core` contains the compare against `tmo` (source); `SMP_TIMEOUT_DIV` is 100 (header); `tmo` is derived from `smp_rd_freq()` |
| **R18** | CMake: `AMINDS_SMP` and `AMINDS_SMP_FAULT_TEST` default OFF; the fault-test-without-SMP refusal and the hash-image refusal exist and **fire** (a scratch configure with each combination exits non-zero when the cross toolchain is present); `smp_rpi4.c` carries `-fno-lto`; ` smp=on` is appended to `_img_cfg` **above** the freeze (line order) |
| **R19** | `msr sp_el1` is preceded in the main path by `add xN, xN, x22, lsl #SMP_STACK_SHIFT` and `add xN, xN, #SMP_STACK_SIZE`; `SMP_STACK_SIZE == 1 << SMP_STACK_SHIFT`; *(ELF)* `g_smp_stack` is 49,152 bytes, 64-aligned; `g_smp_rec` 1,536 bytes, 256-aligned; `g_smp_param` 64 |
| **R20** | `smp_rpi4.h` compiles (host `cc -std=c17 -Wall -Wextra -Werror`) with every offset `_Static_assert` — the record layout and the assembly's offsets are one table |
| **R21** | in each fault slot of `smp_entry.S` the `valid` store is the last store before `b smp_halt` (late path: `state` ← FAULT after it) and a `dsb sy` precedes each of them |
| **R22** | the `str … [x26, #SMP_L_STATE]` of JOINED is immediately preceded (after the `mov`) by `dsb sy`, and no store follows it before `smp_idle` (or the test block) |
| **R23** | the root `CMakeLists.txt` registers `smp_release_check` and `smp_release_unit` (ctest) and the `verify` target runs both |
| **R24** | `tests/check_pmu_confinement.sh`'s `ALLOWED` is exactly `src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S`, and `bash tests/check_pmu_confinement.sh` passes on the tree |
| **R25** | `tools/check_rpi4_driver_syntax.sh` contains the three passes of §2.8 and passes |

### 5.3 The unit test, `releases/R0535_Secondary_Release/tests/host/test_smp_rpi4.c`

Compiled with the host `cc`, `-DSMP_HOST_SEAM`, including `smp_rpi4.c`; fakes for every seam of §2.5 and for `uart0_puts`, `uart0_tx_flush` (output into a buffer; `smp_halt_forever` `longjmp`s back). Memory is a fake: addresses below `0x1000` are a fake low-memory array (the spin words), all others are the real host arrays `g_smp_rec`, `g_smp_param`, `g_smp_stack`. Every seam call appends to an **event log**. A fake secondary is a callback run by the fake `smp_sev` (and optionally later by the fake counter) that fills the record as the assembly would (distinct synthetic values per field, so a printed field cannot be mistaken for its neighbour). The counter advances by 1 tick per read unless a case says otherwise; every test runs under `timeout 20` (a hang = a failure; this is what kills an infinite timeout). Cases:

- **T1** the full event sequence of a three-core all-arrive run equals a golden (`golden_event_order.txt`): the refusal reads, the three canary stores, the three param stores, `dc cvac` + `dsb` on the param line, then **per core in order 1, 2, 3**: `civac(w) dsb rd(w)`, `counter`, `wr(w)`, `cvac(w)`, `dsb`, `sev`, the poll fetches, the snapshot fetches, the spin read-back.
- **T2** a non-zero pre-check: that core has **no** `wr64` and **no** `sev`, result `SPIN_NONZERO`, the line `G3`; the other cores proceed.
- **T3** a core that never arrives: the loop ends when `now − t0 ≥ freq/100` exactly (`freq` = 54 MHz → 540,000), result `TIMEOUT`, the snapshot is read, the `G2` line has the secondary's `estep`/`lstep`; the next core is still released.
- **T4** classification, case by case with synthetic records: `fp=ok/BAD` (each of its three conjuncts alone failing), `join=ok/BAD` (M, C, I each cleared in turn; TTBR0 differing), `stk=ok/BAD` (pattern, `sp`, canary), `smpen=found/set/CLEAR`, `hyp=` every combination of A/B/C, `el`.
- **T5** refusal: `SCTLR_EL1` = 0 (M=C=0), 1 (C=0), 4 (M=0), 5 (passes): the first three print `G4`, perform **no** store, `dc`, `sev` or counter read beyond the sysreg read; the fourth proceeds.
- **T6** once only: a second call prints `[SMP] refused: already-released` and calls no seam but the print.
- **T7** order: no seam call of core n+1's release precedes core n's last poll fetch.
- **T8** parameter publication: `g_smp_param` receives the three fake sysreg values (`TTBR0`, `MAIR`, `TCR`), then `dc cvac` of its address, then `dsb`, **before** the first spin-word store; the stores happen once.
- **T9** canaries: written for cores 1–3 before the first release, value `SMP_CANARY`; checked by the status field; an overwritten canary prints `W2` for that core on this and every later call.
- **T10** status field: `smp=a/3` counts arrived cores; `wk=` shows the fetched counters and `-` for a core not arrived; a core that timed out and arrives before a later call is counted from that call (monotone).
- **T11** fault latch: faults appear in the fake records between calls — a late fault on core 2, an early fault on core 3, a fault on a core that never arrived; each produces `W1` with the right `esr/elr/far/el/vec`, **in core order, on this and every later call, even after the fake records are zeroed**; early wins when both slots are valid.
- **T12** EC decode: every row of the table, plus two unlisted values.
- **T13** formatting: `H16`/`H8` widths and uppercase; `D` unpadded, 0 and large values.
- **T14** `smp_core0_fatal`: the line equals a golden; `uart0_tx_flush` is called after the print and before `smp_halt_forever`; the halt is called once.
- **T15** `smp_rpi4_core0_vectors`: `smp_wr_vbar_el1` receives the address of `smp_vectors_el1` (the test provides a 2 KiB-aligned fake); `(addr & 0x7FF) == 0`.
- **T16** timing arithmetic: `freq` 0 → 54 MHz default; `arr_us`, `seen_us`, `waited_us` for known tick counts.
- **T17** the whole printed output of T1/T3/T11 passes `check_log_grammar.sh` (`G1`–`G5`, `ST`, `W1`, `W2`), and a deliberately malformed line fails it.
- **T18** the read-set: the set of addresses passed to `smp_rd64` in T1 is exactly {the three spin words} ∪ {the named early and late fields of the three records} ∪ {the three canaries} — nothing in a spare word, nothing outside.

### 5.4 The existing checks

- `tools/check_rpi4_boot_image.sh`: passes on the OFF images (unchanged result) **and** on the K-SMP and K-SMP-FAULT images (the FP/SIMD scan, `.bss` size and alignment, `_stack_top`, libc resolution, undefined symbols, entry `0x80000`, the 1 MiB size bound).
- `tests/check_substrate_probe.sh` and `tests/host/*` of R0534: unedited and passing (R6 compares the preprocessed `boot.S`, which has no diff).
- `tests/check_pmu_confinement.sh`: passing, with its one-word change (R24).
- `tools/check_rpi4_driver_syntax.sh`: passing, with its three new passes (R25).
- `tests/check_reference_frozen.sh`: passing.
- The host `verify` ends `rc 0`, **in the Release configuration** (R-DEBUG-DENISE-MEMCMP: the Debug build fails a frozen R0526 check at the base; not this release's and not touched).

### 5.5 No machine-visible change — shown, not asserted

(a) I1: the shipped bytes are identical; (b) the set of files the release changes, intersected with the files the host libraries and tests compile — `src/machine/`, `src/hal/*.c` outside `rpi4/`, `include/aminds/`, `tests/` other than `check_smp_release.sh` and `check_pmu_confinement.sh`'s one word, `reference/` — is empty (`tests/host/untouched_set.sh`, from `git diff --name-only` against the base); (c) `reference/` untouched (`check_reference_frozen.sh`); (d) the host `verify` passes. The Perceptual Oracle at ε = 0 and the barrier-hash comparison are **not rerun**: the milestone's rule ("where it touches what the machine computes") is not engaged, and Manifest §15.7/§23.3 is met by absence in the shipped image. With the option ON, core 0's boot is perturbed (three waits, three lines, three `dc`/`dsb` sequences, one `msr vbar_el1`) and nothing the machine computes changes; the ON images are measurement images, not shipped ones.

### 5.6 Mutants — the checks must fail on each

`tests/host/mutate_smp.sh` (R0532/R0534's pattern: copy the tree to a scratch directory, apply one edit, run the named check(s), require a non-zero exit, discard; the unmutated copy must pass first; an edit whose anchor is not found is an **error of the runner** — exit 2 — never a pass):

| mutant | change | caught by |
|---|---|---|
| M1 | delete `smp_dc_cvac(w)` in `smp_release_core` | R2, T1 |
| M2 | delete the `smp_dsb_sy()` before `smp_sev()` | R2, T1 |
| M3 | swap `smp_dsb_sy()` and `smp_sev()` | R2, T1 |
| M4 | delete `smp_sev()` | R2, T1 |
| M5 | delete `smp_dc_civac(a)` from `smp_fetch` | R3, T1 |
| M6 | add `bl mmu_enable` to `smp_entry.S` | R4, R13 |
| M7 | add `bl uart0_puts` to `smp_entry.S` | R4, R13 |
| M8 | add `bl smp_rpi4_release_all` before `smp_joined:` | R4 |
| M9 | put the EL1 table at +0x80 (`.balign 128` instead of `2048`) | R6 |
| M9b | drop `.balign 0x80` from `SMP_SLOT` | R6 |
| M10 | write FPEN as `#(1 << 20)` | R10 |
| M11 | delete the `bic … #(1 << 10)` before `msr cptr_el2` | R10 |
| M12 | delete the `now - t0 >= tmo` break | R17, T3 (timeout) |
| M13 | call `smp_rpi4_release_all()` before `mmu_enable()` in `kernel_main` | R7 |
| M13b | delete the `(sctlr & 5) != 5` refusal | T5 |
| M14 | replace the conditional SMPEN write by `mov x24, #0x40` / `msr` | R11 |
| M15 | write `HCR_EL2` as `mrs`/`orr`/`msr` | R12 |
| M16 | add a `.bss` clear loop (`__bss_start`…) to `smp_entry.S` | R13 |
| M17 | add `str x0, [x20, #SMP_E_STEP]` after `smp_joined:` | R9 |
| M18 | change a pre-join `str … [x20, …]` to `[x26, …]` | R9 |
| M19 | add `dc cisw, x0` to `smp_entry.S` | R5 |
| M20 | add `sev` to the idle loop | R14, R15 |
| M21 | replace the idle `wfe` by `wfi` | R14 |
| M22 | delete `bic x0, x0, #4` before `msr cnthctl_el2` | R12 |
| M23 | delete `add x0, x0, #SMP_STACK_SIZE` | R19 |
| M24 | delete the canary stores | T9 |
| M25 | make the WARNING print only on the call that first sees the fault | T11 |
| M26 | move the `hvc` out of its `#ifdef` | R15 |
| M27 | delete `mov sp, x5` from `smp_core0_fault` | R6b |
| M28 | delete the `dsb sy` before the JOINED store | R22 |
| M29 | store `valid` before the other fault words | R21 |
| M30 | drop the fault-test-without-SMP refusal | R18 |
| M31 | edit `mmu.c` (add a blank-line-free tail comment) | R8 |
| M32 | `#include "aminds/am_machine.h"` in `smp_rpi4.c` | R1 |
| M33 | restore `check_pmu_confinement.sh`'s `ALLOWED` to two files | R24 (the guard itself fails) |
| M34 | drop `-fno-lto` from `smp_rpi4.c` | R18 |
| M35 | remove the pre-check (`smp_fetch(w)` and its branch) | T2 |

---

## 6. The board sitting (Francesco's; the Italian run sheet is written at Gate 4)

Bare-Metal Target Validation is performed by Francesco alone; a release that reaches it stops and hands off. This section is the contract the run sheet translates.

### 6.1 The images

All three are **Kickstart bench images of one tree** (the `pmu:` field exists only on Kickstart images, ADR-0057 D6.0 as amended by ADR-0072 A2), built from the Gate 3 tree, each in its own git-ignored build directory (`build-*/`, `.gitignore:38`), with the same diskette name, **a name that is not on the card** (`-DAMINDS_DISK_IMAGE=r0535-none.adf`): with no diskette "the stage goes on" (`main.c:1817-1823`), the drive stays empty and the guest shows Kickstart 1.3's insert-disk screen, which is **steady** — the workload of the comparison.

| boot | image name | extra options | what it shows |
|---|---|---|---|
| 1 | `r0535-k-off` | none (`AMINDS_SMP` OFF) | the control: `ratio` and `pmu:` per window, no `[SMP]` output at all |
| 2 | `r0535-k-smp` | `-DAMINDS_SMP=ON` | the three `[SMP]` lines, then ` smp=3/3 wk=…` and `pmu:` per window |
| 3 | `r0535-k-smp-fault` | `-DAMINDS_SMP=ON -DAMINDS_SMP_FAULT_TEST=ON` | as 2 for core 1; cores 2 and 3 fault ≈ 2 s after the boot lines; the WARNINGs on the status lines |

Common to all: `cmake -B build-r0535-<x> -S src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" -DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom -DAMINDS_IMAGE_NAME=<name> -DAMINDS_DISK_IMAGE=r0535-none.adf <extra>` and `cmake --build build-r0535-<x>`; the sha256 and size of each `kernel8.img` and the banner's `[…]` configuration string are written into the run sheet. K-OFF must equal, byte for byte, an image built at the **base** tree with the same name and options (the K-OFF image *is* the base's image: it is what lets the comparison say "the same tree, the substrate off"); the hash is recorded.

### 6.2 Preconditions (gestures)

1. **The card** is as Francesco reported at R0533 and R0534: no `armstub*.bin`, `start4.elf` dated 2026-06-18, the repository's `config.txt`. **If the firmware has changed since, he says so before the sitting** (a changed stub invalidates the hypothesis the sitting tests; R-PROBE-FWREV's trigger). The card's `/aminds/disks/` holds **no** file named `r0535-none.adf` (and nothing else is needed on it).
2. **The rig**, as in any sitting: Pi 4 B Rev 1.5, USB-serial on GPIO14/15 at 115200 8N1, heatsink fitted, HDMI connected as usual. The Pico and the keyboard are **not** needed.
3. **Capture before power:** `stty -F /dev/ttyUSB0 115200 raw -echo` then `cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0535_P<n>.log` (n = 1, 2, 3 for the boots), opened before power is applied and closed (Ctrl-C) after power-off.
4. **A cold start for every boot:** power removed, five seconds, applied. (The firmware writes the stub's words at every power-up; a cold start removes any doubt about what a previous boot's released cores left.)
5. **The image** for the boot is copied to the card as `kernel8.img` (one at a time), with the repository's `config.txt`.

### 6.3 Steps (per boot)

(1) Start the capture; apply power. (2) Let the machine run until the capture holds **at least 36 status lines** (`[R0449 KS] t=…` — about 3 minutes after the banner; P6 needs ≥ 30). (3) Watch the HDMI picture: it should be the steady Kickstart screen throughout; **say if it flickers, freezes or changes in boots 2 or 3 and not in boot 1**. (4) Remove power; Ctrl-C the capture. The three boots follow in the order 1, 2, 3 (the order does not matter for the reading; it is fixed so the run sheet is one sequence). About 15 minutes in all.

### 6.4 Before anything is committed

Each capture is passed through `tests/host/check_log_grammar.sh` (§3.1) **on the original**; a capture that fails it (a lost byte, a NUL, a cable fault: R0532's lesson) is repeated, not "repaired". The committed copies go to `tests/target/01-k-off.log`, `02-k-smp.log`, `03-k-smp-fault.log` with a provenance header (image name, size, sha256, source commit, date, the card state as reported, the saved name, NULs/CRs removed) as R0534's log has. **Nothing else is removed from a capture.**

### 6.5 The pass rule

- **P1 — release (confirms the stub on silicon).** In boot 2, for each core n = 1, 2, 3 a `G1` line: `arrived`, `el=2`, `midr=0x00000000410FD083`, `mpidr` low byte = `n`, `hyp=AB?` (the C letter is recorded), `fp=ok`, `join=ok`, `stk=ok`, `fault=none`. This confirms H-A (core n waits on `0xD8 + 8n`) and H-B (a non-zero word sends it to that address at EL2) as a **validated observation** and closes ADR-0073's "Park-and-release protocol confirmed on silicon" and R-SMP-STUB.
- **P2 — state (recorded, not judged).** For every core the values `sctlr_el2`, `hcr_el2`, `actlr_el2`, `cpuactlr`, `cpuectlr` (before/after), `smpen`, `cptr_el2` (before/after), `cpacr_el1` (before/after), `cnthctl`, `mdcr_el2`, `daif`, `x0`, `cntfrq` are tabulated against core 0's R0534 values and the stub hypothesis, graded A (as predicted) / B (differs, explained) / C (differs, unexplained) as R0534's §5; a value unlike core 0's is a **finding**, not a fail. In particular `cpuectlr` before = `0x40` (SMPEN found set) is the expected case; `smpen=set` or `CLEAR` is a finding about the stub.
- **P3 — no stray fault.** Boots 1 and 2 print no `W1`, no `W2`, no `G2`/`G3`/`G4`/`G5` line.
- **P4 — fault policy (boot 3).** Core 1's `G1` line is clean. Core 2 produces `W1` with `esr>>26 == 0x25`, `far=0x0000001000000000`, `el=1`, `vec=4` (the full `esr` is compared to the expectation `0x96000005`; a different low field is a finding). Core 3 produces **either** `esr>>26 == 0x16`, `el=2`, `vec=8` (`SCR_EL3.HCE` = 1: the EL2 table works on silicon) **or** `esr>>26 == 0x00`, `el=1`, `vec=4` (`HCE` = 0: UNDEFINED at EL1) — both pass, and the outcome is recorded as the observation of `HCE`. The `W1`s are on **every status line from the second one onward** and the status lines continue to the end of the capture (the machine kept running). A missing `W1` fails P4.
- **P5 — idle.** In boot 2, from the fourth status line onward the three `wk` values do not change. A growing count is a **finding** (spurious wake-ups are permitted by the architecture; the cause is attributed — a timer event stream, an unexpected `sev` — not a fail).
- **P6 — core 0 unaffected.** Boots 1, 2 and 3 each reach the Kickstart stage and print at least 30 status lines, with no `pmu=void` and no `health=query-failed` that boot 1 does not also show. **The benchmark comparison is recorded, not a pass condition:** per boot, the median and the range of `ratio`, and of `cyc/inst`, `brmis`, `l1d` per window (`pmu:`), for K-SMP and K-SMP-FAULT against K-OFF; equal `inst` per window with `cyc` differences attributed by `brmis` (R0532 A2's P3 rule) is the expected reading; a median `ratio` difference above 1 point or a `cyc/inst` difference above 2 % is reported as a candidate effect and bounded by the layout lottery (≈ 6.3 %, R0460) — this **bounds**, it does not prove; R0536 measures inside one image.
- **P7 — grammar.** Each capture passes `check_log_grammar.sh`.

### 6.6 What each outcome means

- **P1 holds, P2–P7 hold:** the park-and-release protocol is confirmed on silicon; the substrate (release, EL2 sequence, join, FP, vectors, fault policy) works; R-SMP-STUB, the ADR-0073 row, R-PROBE-TRAP (writes) and R-PROBE-TCPAC close; R0536 may start from idle cores that are an observation.
- **P1 fails, with step markers:** R0535 stops at Gate 4. The `G2` lines are the diagnosis (§4); nothing else in the image is affected (core 0 continued). A revised release is a new Gate 2 for the affected step, not a Gate 3 patch.
- **P1 holds, P4 fails:** the release works and the fault report does not: a Gate 3 bug in the vectors or the latch; the substrate's *policy* (a) is unproven on silicon until a repeat.
- **P1 holds, P6 shows an effect:** the idle cores are not free; recorded with the figures; **not** a go/no-go (that is R0538's). It makes R0536's in-image measurement more important, not less.
- **P2 findings** (e.g. `hyp=AB-`, `smpen=set`, `x0` ≠ 0, `hcr_el2` ≠ 0): updates to the stub hypothesis; if they contradict a design assumption (ADR D3), Gate 4 says so and the ADR is amended before anything ships on it.

### 6.7 The timeout and arrival-time measurement

`arr_us` (the secondary's own `CNTPCT_EL0` at the join, minus core 0's `t0` before the store) and `seen_us` (core 0's poll observing it) are printed for each core. They are the first measurement of the arrival latency; Gate 4 tabulates them. **R-SMP-TIMEOUT:** if any `arr_us` exceeds 2,000 (a fifth of the 10 ms timeout) the timeout is revisited at Gate 4 (the margin G0 §3.5 claimed was 100×); the 2 s fault delay is checked against the first status line's time.

---

## 7. Acceptance (Gate 4)

| id | criterion | evidence |
|---|---|---|
| A1 | I1: OFF images byte-identical (plain **and** Kickstart bench, ROM present — required); the other configurations covered by R7/R8, not by hash; Gate 4 states which sitting benchmarked a tree equal to the base's source (boot 1's image *is* the base's image) | `offbuild_identity.sh`, hashes |
| A2 | `check_smp_release.sh` R1–R25 pass (R2, R6, R19 on the objects when the toolchain is present; stated SKIP otherwise); all 37 mutants (M1–M35, M9b, M13b) fail it or the unit test | their logs |
| A3 | `test_smp_rpi4.c` T1–T18 pass | its log |
| A4 | `check_rpi4_boot_image.sh` passes on OFF, K-SMP and K-SMP-FAULT; `check_rpi4_driver_syntax.sh` and `check_pmu_confinement.sh` pass | `verify` logs |
| A5 | host `verify` rc 0 (Release); `untouched_set.sh` empty intersection; `check_reference_frozen.sh` passes; the R0534 checks unedited and passing | logs |
| A6 | the sitting: P1–P7, the outcomes of §6.6 stated, the P2 table, the P6 comparison, the §6.7 measurements | `tests/target/` captures; `docs/gate4_board_sitting.md` (Gate 4 writes it with the run sheet) |
| A7 | the register rows of ADR-0074 updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` at the freeze: R-SMP-STUB and ADR-0073's row closed **only if P1 holds**; R-PROBE-TRAP/TCPAC closed with the readings; R-PROBE-FRAGMENT, R-0008-D25, R-PLAIN-WERROR recorded as done; R-SMP-ASYNC, R-SMP-STACKSIZE, R-SMP-FP0, R-SMP-FLIP, R-SMP-TIMEOUT opened | the freeze commit |
| A8 | every committed capture passes the grammar check and contains no stub or firmware byte (the `[SMP]` lines print the project's own records and the registers' values, not the stub's code) | the logs |

## 8. Out of scope

Any machine work on a secondary; printing from a secondary; C on a secondary; the GIC and any interrupt unmasking (R0539); the barrier and its measurement (R0536); the line profile (R0537); the prefetch fields (Q7, "misurare prima"); lifting `-mgeneral-regs-only` (*SIMD Paths*) and enabling FP/SIMD on core 0 (R-SMP-FP0); flipping `AMINDS_SMP` on by default (R-SMP-FLIP); any change to `boot.S`, `mmu.*`, `link.ld`, `reference/`; the probe fragment's deletion (D11); the Debug build's R-DEBUG-DENISE-MEMCMP; the formal concurrency model and `LDAR`/`STLR` (R0536's Gate 0).
