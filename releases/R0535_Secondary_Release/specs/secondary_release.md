# R0535 — Secondary Release: specification (Gate 1), revision 2

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; rule 13: Gates 0, 1 and 5 stay on Sonnet in an escalated release; Gate 0 ran on Opus, a recorded rule-14 deviation). **Status: Gate 1 revision 2 DONE 2026-10-09 (revision 1 was blind Gate 2 attempt 1's input; its verdict, PASS WITH CONDITIONS, `docs/gate2_blind_review_1.md`, is applied below); awaiting the Gate 2 owner's reading of revision 2 and Francesco's ratification of ADR-0074 (A-Q2, A-Q3).** Documents only: no `src/`, `include/`, `tests/`, `tools/`, ADR (outside the release folder), Manifest or Roadmap edit; `reference/` untouched; nothing run on the board; nothing committed. **No `src/` code is written before ADR-0074 is ratified** (§6.3).

## Revision 2 — what changed, per finding

Input: `docs/gate2_blind_review_1.md` (blind Gate 2, attempt 1, Opus 5.5, against `48c0933e`): BL-1, BL-2, BL-3, C1–C12, m1–m10. Every finding is applied as the review states it; a row says where. Nothing in the invariants I1–I10 is weakened; I3 gains the rule that protects it (R27). The same table for the ADR is at the top of `docs/adr_0074.md`.

| finding | what changed in this specification | where |
|---|---|---|
| **BL-1** (ESR EC citations) | `ddi0487_md_esr_ec_rows.txt` now carries PDF p8642's four abort rows **complete** (`0b100000`/`0b100001` Instruction Abort from a lower Exception level / "taken without a change in Exception level"; `0b100100`/`0b100101` Data Abort likewise) and its header is corrected (revision 1 said the abort rows were in `ddi0487_md_esr_el1_ec.txt`, which has only `0b100100`/`0b100101` cut at "Data Abort exception taken"). **`0x07` and `0x18` are table rows** (ESR_EL1's table, PDF p8640 and p8641: re-read for this revision; the reviewer's reading that they come only from field text and pseudocode is corrected) and are excerpted. `verify_quotes.sh` 127 → 157 checks | §2.5 (EC table note), `docs/sources/` |
| **BL-2** (R0460's spec) | R0460's `specs/pmu_instrument.md` §7 (`:218-225`) is annotated in place at ratification (ADR Amends 7); the guard `tests/check_pmu_confinement.sh` changes its **header (`:2-4`) and its PASS message** with the allow-list, not only `ALLOWED`; R24 checks all three, M33b | §2.8, R24, M33b |
| **BL-3** (FP: narrowing, deferral, A-Q3) | Francesco's "FPU solo sui core rilasciati" is recorded as a **narrowing** of R0533 Q3 and of Gate 0's Q1 (A) offer, in his words; core 0's FP is deferred out of this milestone's release unless A-Q3 (a); the Roadmap item (`Aminds_Strategic_Roadmap_v2.1.md:302`) and the milestone's standing constraint are named in the ADR's Amends | opening paragraph, §0 G1-1, I7, §8; ADR Amends 8–9, A-Q3 |
| **C1** (§16.3, copied constants) | structural rule **R26** ties `SMP_SCTLR_EL1_INIT`, `SMP_SPSR_EL1H`, `SMP_SCTLR_MCI`, `SMP_STACK_SIZE` to `boot.S:106,110`, `mmu.c:64-66`, `link.ld:93`; the listing uses the macros (`movz`/`movk` of `SMP_SCTLR_EL1_INIT`) instead of literals; `SMP_ULL` lets the stack pattern and the canary be used from assembly; ADR D4.1 narrowed to MAIR/TCR/TTBR0; mutants M40–M43 | §2.2, §2.4, §5.2 R26, §5.6 |
| **C2** (rules and mutants) | count corrected: revision 1 had **26** rules (R1–R25 and R6b), not 25; R16, R20, R23, R25 now have mutants (M36–M39); new rules **R27** (the EL1 handler's `tbnz x7,#2` early/late selection, mutant M44) and **R28** (m8's guard, M45); R10 requires `mrs fpcr` before `STEP_E 16` (M46). Now **29 rules, 53 mutants** | §5.2, §5.6, §7 A2 |
| **C3** (object rules under `-O3`) | on target `smp_fetch` is **one** `asm volatile` block (`dc civac; dsb sy; ldr`) and `smp_release_core` is `noinline`, the host seams kept separate; R2/R3 run on the real K-SMP objects at Gate 3; **no SKIP at Gate 4**; M48, M49 | §2.5, §5.2 |
| **C4** (TFP trap goes to EL2) | a `CPTR_EL2.TFP` trap is taken **to EL2** and recorded by the EL2 table (`el=2 vec=8`); only a `CPACR_EL1.FPEN` trap reaches the EL1 table (`el=1 vec=4`); §4 table and G1-6 corrected | §0 G1-6, §4 |
| **C5** (B2.11 precondition, granule) | rule 1's precondition ("all assign the same shareability attribute") is stated, with the reading that a Device alias is treated as Outer Shareable (D7.5.9.5) and RAM is Inner Shareable: the technique's applicability is **[inferred]**; the granule sentence fixed (a granule ≤ 256 B is what the layout needs) | §2.2 notes; ADR D7.6 |
| **C6** (`HCE`) | P4 says the pinned stub predicts core 3 `el=2 vec=8` (`SCR_HCE`, `armstub8.S:60,66,123-124`); `HCE` = 0 passes P4 but is a finding against R-SMP-STUB and ADR-0073 A2, with an owner for proving the EL2 table on silicon (R-SMP-EL2TABLE) | §3.2, §4, §6.5, §6.6 |
| **C7** (interrupts as wake sources) | interrupts are WFE wake sources (D1.7.1.4, p7266, excerpted), the stub enables the GIC CPU interface on cores 1–3; `IMO`/`FMO`/`AMO` = 0 (step 8) is a stated reason; graded **[inferred]** (the A/B masking tables were not extracted) | ADR D3 step 8, D8.3 |
| **C8** (Release Document) | `R0535_Secondary_Release.md` revised | Release Document |
| **C9** (contradicted comments) | `boot.S:5-11` and R0123 `boot_sequence.md:20-24` recorded as a register row with an owner (R-SMP-COMMENTS) | ADR Register |
| **C10** ("trap to EL3 hangs") | regraded **[inferred]** (`VBAR_EL3` is UNKNOWN and never written) | ADR D3, D6.7, Consequences; §4 |
| **C11** (walker coherence, map coupling) | walker coherence stated in D4; the coupling to `mmu.c`'s map is a register row (R-SMP-MAPCOUPLE) | ADR D4.5, Register |
| **C12** (`spin_cpu3`) | Context 2 notes `spin_cpu3` overlays `stub_magic`/`stub_version`, which the firmware clears (`armstub8.S:188-201`); the pre-check already covers a non-zero word | ADR Context 2 |
| **m1** | D3 step 7's rationale corrected (the stub zeroes the prefetch fields itself) | ADR D3 |
| **m2** | OFF identity for the configurations not hashed rests on edit 5 being codegen-neutral and edits 1–4 vanishing in the preprocessor: **[inferred]**, said so | §2.6, §5.1; ADR D1.4 |
| **m3** | `CPTR_EL2`'s reset value `0x33FF` (S1) stated beside S5's "UNKNOWN" | ADR D5.2 |
| **m4** | ADR D9 now says five edits | ADR D9 |
| **m5** | P5 is **recorded**, not a pass condition, with a prediction `wk` ≈ 3/2/1; §3.2's `1/2/2` replaced | §3.2, §6.5 |
| **m6** | `smp_release_core`'s pseudocode sets `seen` on both exits; the `cntpct` reads are unordered (no `isb`), pipeline-scale error accepted at the 2 ms scale and disclosed | §2.5, §6.7 |
| **m7** | failure-table row 1 rewritten (the stub never clears its word; `estep=0` also fits a fault at the step-1 marker) | §4 |
| **m8** | `smp_core0_fault` gets a one-shot guard (a flag word, six instructions); R28, M45 | §2.4, §5.2 |
| **m9** | CMake refuses `AMINDS_SMP` with `AMINDS_SUBSTRATE_PROBE`; R18, M47 | §2.7 |
| **m10** | an `ESR.ISV` value `0x97…` is still EC `0x25`: a pass | §3.2, §6.5 |

**Points where this revision decided something the review left open** (a reviewer should look at them first): (1) the number of new rules (R26–R28) and mutants (M5b, M33b, M36–M49); (2) the one-shot guard's mechanism (a flag word in `.bss`, not a stack-range test, which a fatal-stack overflow would defeat); (3) `SMP_ULL` in `smp_layout.h` (needed so the pattern macros can be used from assembly); (4) the owner named for R-SMP-EL2TABLE; (5) the fault-test example's `wk=3/2/1`.

Authority order while the release is open (Manifest §11.1): Manifest → the Release Document → this specification and `docs/adr_0074.md` → the checks → the implementation. Evidence: `docs/gate0_research.md` (cited **G0 §n**), `docs/adr_0074.md` (cited **ADR D*n***), `docs/sources/` (`verify_quotes.sh`, 157 checks). Grades as in the ADR: **[read]**, **[inferred]**, **[hypothesis]**. The firmware stub is cited at `raspberrypi/tools` `fc0e73c1` and is hypothesis-grade until a released core is observed.

Francesco's answers of 2026-10-09 (his words, *"R0535: Q1 A (solo kernel speciali, FPU solo sui core rilasciati), Q2 sì, Q3 sì,4 sì, Q5 tieni, Q6 sì"*) fix: an OFF-default option `AMINDS_SMP` in special kernels only; FP/SIMD enabled **only on the released cores** (a **narrowing**, in his words, of his R0533 Q3 "sì" - "enable in R0535 on every core", `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md:513-519` - and of Gate 0's own Q1 (A) offer, "FP/SIMD is enabled on every core in ON images", `releases/R0535_Secondary_Release/docs/gate0_research.md:651-654`; core 0's share is deferred and is **A-Q3**, ADR-0074); core 0 vectors with one `FATAL` line; the `[SMP]` lines, the status field and the WARNING; the deliberate-fault image; the probe fragment kept OFF; `SMPEN` set only if clear, by that one bit. They are decisions on Gate 0's questions, **not** a ratification of ADR-0074.

## 0. Where this specification differs from Gate 0's design, and why

Gate 0 is a research record; Gate 1 may revise a [proposal] with a reason. Each row is a change a reviewer should look at first.

| # | Gate 0 said | This specification | reason |
|---|---|---|---|
| G1-1 | `boot.S` gains core 0's FP enable inside the option (`R0535_Secondary_Release.md`, "Affected subsystems"; G0 §4.6) | **`boot.S` has no diff.** Core 0's `CPACR_EL1`/`CPTR_EL2` are not touched | Francesco's Q1: "FPU solo sui core rilasciati" - a **narrowing** of R0533 Q3 and of Gate 0's Q1 (A), his decision, not a restatement; it defers the Roadmap's "FPU and SIMD unit enabled on every core" (`:302`) for core 0 (ADR A-Q3: where it goes) |
| G1-2 | the shared `MAIR`/`TCR` constants move to a header both `mmu.c` and the `.S` include (G0 §4.5) | the secondary reads `TTBR0_EL1`, `MAIR_EL1`, `TCR_EL1` from `g_smp_param`, filled by core 0 from its own live registers; **`mmu.c`/`mmu.h` have no diff** | `g_level1` is `static`; `TTBR0` cannot be had otherwise; a copy of core 0's registers cannot disagree with core 0 (ADR D4) |
| G1-3 | `CPACR_EL1.FPEN` written at EL1 after the drop (G0 §4.6) | written **at EL2, before the drop** | the EL1 write is trapped by `CPTR_EL2.TCPAC` (`ddi0487_md_cpacr_el1_msr.txt`, new excerpt), unobserved on cores 1–3 (ADR D5.2) |
| G1-4 | C is allowed on a secondary after the join (G0 §4.1) | **assembly only, entry to idle**; no `bl`/`blr` | the report needs none; "the call graph is empty" is checkable (ADR D8.1) |
| G1-5 | arrival flag by store-release / load-acquire (G0 §3.5) | `dsb sy` before the flag store; core 0 reads by `civac`+`dsb sy`+load | `LDAR`/`STLR` definitions not extracted; the DSB text is [read] (ADR D7.4) |
| G1-6 | a secondary reports `fpcr` after the join | the proof `mrs fpcr` runs **before** the join, at EL1 (after `STEP_E 15`, before `STEP_E 16`: R10), so a trap is recorded by the early slot; its value is stored after the join. A `CPACR_EL1.FPEN` trap is taken by the **EL1** table (`el=1 vec=4`); a `CPTR_EL2.TFP` trap is taken **to EL2** and recorded by the **EL2** table (`el=2 vec=8`) ("Traps … to EL2", `ddi0487_md_cptr_el2_tfp.txt`); a `CPTR_EL3.TFP` trap goes to EL3 (a hang named by the marker [inferred]) | a trap must be named even if the join is what is wrong |
| G1-7 | (not in G0) | **a stack proof**: `stp`/`ldp` a pattern through `SP_EL1` after the join, recorded as `stk=` | "per-core stacks" is an objective of the release; without a use the stack would be unexercised |
| G1-8 | (not in G0) | a **wake counter** per core in its own line; `wk=` in the status field | makes "idle" an observation (P5) |
| G1-9 | (not in G0) | **`tests/check_pmu_confinement.sh` fails** on `smp_entry.S` (it names `mdcr_el2`; measured on a scratch assembly of the listing in §2.4: 4 code references after comment stripping) → its allow-list gains the file (ADR A-Q1) | a finding, not a choice; the alternative (hiding the register) is a hack |
| G1-10 | 12 structural rules, 16 mutants (G0 §7.1) | revision 1: 26 rules (R1-R25 and R6b; revision 1's text said 25) and 37 mutants; **revision 2: 29 rules, 53 mutants** (§5) | the design changed shape (G1-1…G1-8); revision 2: C1, C2, m8 |

## 1. What is being built, and the invariants it must keep

When `AMINDS_SMP` is ON (default OFF), core 0 — **after `mmu_enable`, never before** — releases cores 1, 2, 3 from the firmware's spin table into project code, one at a time. Each secondary, in assembly, configures its own EL2 state, drops to EL1, joins core 0's translation tables, proves FP/SIMD and its stack, writes a record of everything it read and wrote, and idles in `wfe`. Core 0 reads the records and prints them; it also gets exception vectors with a named `FATAL` stop. The same code with `AMINDS_SMP_FAULT_TEST` also makes core 2 and core 3 fault on purpose. **Nothing the machine computes changes.**

**Invariants** (each is checked, §5; ADR-0074 is the reasoning):

- **I1 — nothing shipped changes.** With `AMINDS_SMP` OFF every configuration's `kernel8.img` and `.elf` are byte-identical to the base's, **for the configurations the hashes cover** (plain and Kickstart bench, §5.1); for the others `boot.S` (no diff at all) and the generated build files are checked. `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt` have no diff.
- **I2 — `mmu_enable` precedes the first release and never runs again.** The release function refuses unless `SCTLR_EL1.M` and `.C` are 1 and refuses a second call; no secondary can reach `mmu_enable`, `build_tables`, a set/way instruction.
- **I3 — one writer, one attribute per line.** Early area: the secondary, MMU off, Device stores. Late area: the secondary, after the join, cacheable. `g_smp_param`: core 0 (cacheable, then cleaned). Core 0 never writes a record line after the `.bss` clear. The mechanism that keeps it in the EL1 fault handler is the `tbnz x7, #2` selection (R27).
- **I4 — every core-0 load of a record or spin word is `dc civac`, `dsb sy`, load** — through the single function `smp_fetch`.
- **I5 — core 0 never hangs on a secondary.** The wait is bounded (`CNTFRQ/100` ticks, 10 ms); a failure is a printed line with the secondary's last step.
- **I6 — secondaries never print, never `sev`, never touch the UART, the PMU globals or `.bss`, never call anything.**
  *[ADR-0075 (R0536) annotation, RATIFIED by Francesco 2026-10-10 ("R0536: A-Q1 sì, A-Q2 a, A-Q3 sì"): in `AMINDS_SMP_BARRIER` images a worker touches `.bss` in exactly two ways — it **writes** its own acknowledgement cell `g_bar_ack[n−1]` (and its own late record line, as in R0535), and it **reads** `g_bar_ctl`, `g_bar_dat`, `g_bar_ring` and the machine's record ring inside `g_machine`; ADR-0075's rule B3 confines its stores and B19 its control-cell loads. "Never print, never `sev`, never touch the UART or the PMU globals, never call anything" stand unchanged (rule B2).]*
- **I7 — FP/SIMD is enabled on cores 1–3 only** (Francesco's narrowing; core 0's enable is deferred, A-Q3). `-mgeneral-regs-only` stays; the image contains no FP/SIMD instruction.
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
| `src/hal/rpi4/CMakeLists.txt` | edit | two options, three refusals (fault test without SMP; hash image; probe), sources with `-fno-lto` (§2.7) |
| `CMakeLists.txt` (root) | edit | register the structural check and the unit test beside R0534's (`:3617-3618`, `:4197-4200`) |
| `tests/check_pmu_confinement.sh` | edit | `ALLOWED` gains `src/hal/rpi4/smp_entry.S` (ADR A-Q1, Francesco's "sì"); **its header (`:2-4`) and its PASS message change with it** (§2.8, BL-2) |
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

#endif
```

Notes. **`SMP_E_*`/`SMP_L_*` are the record's layout and the only copy**: the C struct (§2.3) is checked against them by `_Static_assert`, the assembly uses them directly. **Alignment:** `g_smp_rec` is 256-aligned, so the early area (offsets `0x00–0xFF`) and the late area (`0x100–0x1FF`) are four whole 64-byte lines each, and no line is shared between cores or between the two areas. The late area's lines: line 0 (`state`, `arrival`, `fpcr`, …), line 1 (`wakes` alone, so a wake store never contends with core 0's polling of `state`), line 2 (the fault slot), line 3 (`sp`). **The Cortex-A72's cache line is 64 bytes** (R0534 V10: "64-byte lines") [read]. What the layout needs of the Write-Back granule (B2.11: "Location refers to any byte within the current coherency granule") is only that **no granule spans two areas** written with different attributes or by different agents: every area starts on a 64-byte line and the early and late areas are 256 bytes each, so this holds for any granule up to 256 bytes. The granule (`CTR_EL0.CWG`) was not read on the board; that it is at most 256 bytes is **[inferred]** from the 64-byte line. (Revision 1 said the granule "is not narrower than a line", which points the wrong way: a *wider* granule is the hazard.) **B2.11 rule 1's precondition** ("If the mismatched attributes for a memory location all assign the same shareability attribute to a Location that has a cacheable attribute") is **not literally met**: the early area is accessed as Device by the secondary (MMU off; the by-VA maintenance treats Device as Outer Shareable: "For Device memory … these instructions affect the caches of all PEs in the Outer Shareable shareability domain", D7.5.9.5 [read]) and as Normal Write-Back Inner Shareable by core 0. The rule's technique (clean before the other agent reads, invalidate before core 0 reads, to the PoC) is used on that reading; its applicability to a Device-versus-Normal-Inner-Shareable pair is **[inferred]**, and P1 on the board is its test.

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
extern uint64_t    g_smp_c0_faulted;                              /* one-shot guard of smp_core0_fault (m8)   */

#endif
```

The header also declares the four public functions and the symbols the assembly and the C share (nothing else is exported). The arrays and the flag word `g_smp_c0_faulted` are **non-`static`** (the assembly names them), defined in `smp_rpi4.c` (a `-fno-lto` unit, so the symbols exist for the link). They are in `.bss`, which `boot.S`'s `at_el1` clears with the MMU off **before** `kernel_main` (`boot.S:131-138`) and before any release.

### 2.4 `smp_entry.S` (normative listing)

The structural checks (R4, R6, R9–R15, R19, R21, R22, R26–R28) are written against these shapes; Gate 3 may add comments, labels and blank lines and may rename nothing a check names, and may not change an order, a base register or a value. The listing was **assembled for this Gate** (revision 1 at Gate 1 and again for revision 2, in a scratch directory outside the tree) with `aarch64-none-elf-gcc -c -mcpu=cortex-a72 -mgeneral-regs-only` (with and without `-DAMINDS_SMP_FAULT_TEST`), linked against stub definitions of the six external symbols, disassembled, and its text passed through the boot-image check's FP/SIMD regexp (no hit); the sections measure **1,068 bytes** of `.text.smp` (**1,136** with the fault test) and 4,096 bytes of `.text.smp_vec` (two tables of 2 KiB) - revision 1's 1,044 / 1,112 plus the 24 bytes of the one-shot guard (m8); the vector tables sit at `0x…800` and `0x…000`, 2 KiB aligned, and the slots at `+0x80·k` in both tables; after comment stripping the file has 4 references to `mdcr_el2` (G1-9). The four constants of C1 are used as macros: `movz`/`movk` of `SMP_SCTLR_EL1_INIT` assemble to `0x30D00800` and the four halves of `SMP_STK_PATTERN` to `0xA55A`. **Comments use `/* */` only** (the guard `check_pmu_confinement.sh` strips `//` and `/* */`; a `#` or `@` comment would not be stripped and would be read as code).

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
    movz    x0, #(SMP_SCTLR_EL1_INIT & 0xFFFF)
    movk    x0, #(SMP_SCTLR_EL1_INIT >> 16), lsl #16   /* the macro, tied to boot.S:106 by R26 */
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
    adrp    x5, g_smp_c0_faulted             /* one-shot (m8): a fault inside smp_core0_fatal or the */
    add     x5, x5, :lo12:g_smp_c0_faulted   /* UART wait hook halts instead of re-entering for ever */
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
```

Reading notes (the reasoning is in the ADR; these are the points a Gate 2 reader checks first):

- **Registers across the sequence:** `x20` = this core's record (early area), `x21` = n, `x22` = n−1, `x23` = `x0` at entry, `x24` = `CPUECTLR_EL1` as found, `x25` = `FPCR` (the proof), `x26` = the late area. None is caller-saved by anyone: nothing calls the secondary and it calls nothing.
- **Step markers:** steps 1–18 are Device stores to `SMP_E_STEP`; steps 19–21 are cacheable stores to `SMP_L_STEP`. A core that stopped has `E_STEP` = k (k ≤ 18) or `L_STEP` ≥ 19; the early marker is **not** touched after step 18 (I3).
- **`STEP_E 18` is the last store through `x20`**; the `msr sctlr_el1` that follows is the join. After `smp_joined:` every store and load of the record uses `x26`, and the stack uses `sp`.
- **The fault handlers** read `MPIDR`, compute the record from `x0`, read the four syndrome registers, store, `dsb sy`, store `valid` **last**, `dsb sy`, halt (late path: then `state` ← FAULT, `dsb sy`). They use `x0`–`x7` and `x15` and **no stack**.
- **`smp_core0_fault`** is the only code with `mov sp` and the only `bl` in the file. **Its first six instructions are the one-shot guard (m8; R28):** `g_smp_c0_faulted` (a plain `.bss` word, core 0 the only reader and writer, cleared with the rest of `.bss`) is read; non-zero means a fault happened *inside* the fatal path (`smp_core0_fatal`, the UART driver, its wait hook) and the core halts at once, silently - the first fault's line is whatever the ring held; zero is set to 1 and the path goes on. A stack-range test was rejected: an overflow of the 4 KiB fatal stack would defeat it. Cost: six instructions and 24 bytes, on core 0's fault path only.
- **`smp_fault_el1`'s early/late selection** is `mrs x7, sctlr_el1` then `tbnz x7, #2, smp_fault_el1_late`: the one mechanism that keeps I3 for a fault (a Device store before the join, a cacheable one after it). R27 checks it; before revision 2 deleting it passed every check.
- **The test path** (`#ifdef AMINDS_SMP_FAULT_TEST`): `0x10_0000_0000` is `movz x1, #0x10, lsl #32`; the core waits 2 s on `CNTPCT_EL0` first (`CNTFRQ << 1`, valid because `SMP_FAULT_DELAY_S` is 2; a different delay is a different, reviewed edit).

### 2.5 `smp_rpi4.c` — core 0's side

Includes: `<stdint.h>`, `<stddef.h>`, `"uart0.h"`, `"smp_layout.h"`, `"smp_rpi4.h"`. Nothing else (I8). Compiled `-fno-lto` (§2.7). Defines the four arrays and the flag word `g_smp_c0_faulted` of §2.3 and the private state below.

**Seams** (R0534's pattern: all hardware access in one block, `#ifndef SMP_HOST_SEAM … #endif`; the host test defines `SMP_HOST_SEAM` and supplies these with an event log). **Revision 2 (C3):** on target the read protocol is **one** `asm volatile` block, so the optimiser cannot put a spill load or an unrolled copy between the maintenance, the barrier and the load; the host build composes the same three steps from separate seams so the event log shows them. `smp_release_core` is `__attribute__((noinline))`, so the three-core loop in `smp_rpi4_release_all` cannot unroll it into three `sev`.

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
static inline uintptr_t smp_entry_addr(void)              { return (uintptr_t)smp_secondary_entry; }
static inline void     smp_halt_forever(void)             { for (;;) { __asm__ volatile("wfe"); } }
#else   /* host test: the same protocol from separate seams (supplied by the test, event-logged) */
static uint64_t smp_fetch(uintptr_t a) { smp_dc_civac(a); smp_dsb_sy(); return smp_rd64(a); }
#endif
```
(`SMP_SR_*` are four small integers in `smp_rpi4.h`; they are not hardware encodings.) `smp_wr64` and the target `smp_fetch` are inline assembly, never a C dereference (address `0xE0` is read; a constant-address dereference is undefined behaviour an optimiser may rewrite - R0534's reasoning). On target there is no `smp_rd64` and no separate `smp_dc_civac`: the only load of a record or spin word is inside `smp_fetch`'s block. **Unordered counter reads (m6):** `mrs cntpct_el0` is not ordered without an `isb`; `arr_us`, `seen_us` and `t0` carry a pipeline-scale error (tens of ticks of a 54 MHz counter), acceptable at the 2 ms scale of the measurement and disclosed; no `isb` is added.

**The read protocol (I4)** is `smp_fetch`: `dc civac` on the address, `dsb sy`, the load. It is the only function that loads a record or a spin word.

**Addresses:** `SMP_SPIN_WORD(n)` = `SMP_SPIN_BASE + 8*n`; `SMP_REC_EARLY(n)` = `(uintptr_t)&g_smp_rec[(n)-1]`; `SMP_REC_LATE(n)` = `SMP_REC_EARLY(n) + SMP_LATE_OFF`; `SMP_STACK_BASE(n)` = `(uintptr_t)g_smp_stack[(n)-1]`; field address = base + the `SMP_E_*`/`SMP_L_*` offset.

**Private state (core 0 only, plain statics):**

```c
typedef enum { SMP_R_NONE = 0, SMP_R_SPIN_NONZERO, SMP_R_ARRIVED, SMP_R_TIMEOUT } smp_result_t;
typedef struct { int valid; int late; uint64_t esr, elr, far_, spsr, vec, el; } smp_fault_t;   /* latched */
static struct { int released; smp_result_t result[SMP_NSEC + 1]; int arrived[SMP_NSEC + 1];
                smp_fault_t fault[SMP_NSEC + 1]; int canary_bad[SMP_NSEC + 1]; } g_smp;     /* index = core number */
```

**`smp_snapshot(n, smp_rec_t *r)`** fills `*r` by `smp_fetch` of **exactly the named fields** of the early and late areas (not the spare words) — the read-set is a golden (T18).

**`smp_release_core(n)`** (`__attribute__((noinline))`; returns the result, the snapshot, the timing; prints nothing):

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
    arrived = (smp_fetch(SMP_REC_LATE(n) + SMP_L_STATE) != 0)
    now = smp_rd_counter()                                /* read on every iteration, after the fetch (m6) */
    if arrived:                                           result = ARRIVED;  break
    if now - t0 >= tmo:                                   result = TIMEOUT;  break      /* tmo = freq / SMP_TIMEOUT_DIV */
seen = now                                                /* set on both exits */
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
**One writer to shared memory:** every store in the unit is `smp_wr64` and its first argument is one of: a spin word, a `g_smp_param` field, a stack-base canary (R16). (The only other store is the assembly's `g_smp_c0_faulted` flag, core 0's own word.)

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

**Where each name's row is (BL-1, revision 2):** all in `docs/sources/ddi0487_md_esr_ec_rows.txt`, which quotes the table rows from ESR_EL1's table - `0x00` unknown (PDF p8640), **`0x07` fp-simd-trap (p8640, "Access to SME, SVE, Advanced SIMD or floating-point functionality trapped by CPACR_EL1.FPEN, CPTR_EL2.FPEN, CPTR_EL2.TFP, or CPTR_EL3.TFP control.")**, **`0x18` sysreg-trap (p8641)**, `0x20`/`0x21` iabt-lower / iabt-same (p8642: "Instruction Abort from a lower Exception level." / "Instruction Abort taken without a change in Exception level."), `0x22` pc-align and `0x26` sp-align (p8642), `0x24`/`0x25` dabt-lower / dabt-same (p8642: "Data Abort exception from a lower Exception level." / "Data Abort exception taken without a change in Exception level.") - and from ESR_EL2's table `0x15` svc64 and `0x16` hvc64 (p8714; ESR_EL1's table has no HVC row). "Without a change in Exception level" is what makes `0x25` mean *same EL* and so P4's `0x96000005` mean `dabt-same`. The pairing of value and meaning in the flattened table is by adjacency in the page's value and meaning lists, graded [inferred]; for the abort rows it is confirmed by the meanings' own words.

**Formatting helpers** (own, no `printf`): `H16` = `0x` + 16 uppercase hex digits, `H8` = `0x` + 8; decimals unpadded; the buffer is local to each helper call and handed to `uart0_puts`. The line is built from many `uart0_puts` calls (the ring is 4 KiB, `uart0.c:114-116`; the three boot lines are ≈ 1.7 KB, ≈ 0.15 s of UART time, and the print may stall through the ring exactly as the boot lines before it do).

### 2.6 `main.c` — five small edits

All are `#ifdef AMINDS_SMP`, except the fifth:

1. After `#include "am_pmu_rpi4.h"` (`main.c:21`): `#ifdef AMINDS_SMP` / `#include "smp_rpi4.h"` / `#endif`.
2. In `kernel_main`, **immediately before `mmu_enable();`** (`:2800`, after `marker("3 …")` at `:2798`): `smp_rpi4_core0_vectors();` — so a fault inside `mmu_enable` itself is caught and named.
3. Immediately after `marker("4 MMU and caches ENABLED - …");` (`:2809`) and before `marker("5 …")` (`:2811`): `smp_rpi4_release_all();`.
4. In `ks_on_status` (`:1997`), as the first statement after `(void)ctx;`: `smp_rpi4_status_field();` — so the field follows the `pmu:` field guest.c prints (`guest.c:1197`) and precedes ` fifo_empty_drains=`.
5. **R-PLAIN-WERROR (the trigger fires here):** `static void vs_status(void)` (`:1195`) becomes `static __attribute__((unused)) void vs_status(void)` with a one-line comment above it: `/* R-PLAIN-WERROR (R0535): unused without AMINDS_KICKSTART; no code change */`. Not under `#ifdef`: it is the same in every image and changes no instruction (the Kickstart image's bytes do not change; the plain image now builds without `-Wno-error=unused-function`).

Nothing else in `main.c` moves. In OFF images edits 1–4 vanish in the preprocessor; edit 5 is an attribute. **Grade (m2):** for the two configurations the hashes cover (§5.1) OFF identity is *shown*; for every other configuration it rests on edit 5 being code-generation-neutral and on edits 1–4 disappearing in the preprocessor - **[inferred]**, not proved by hash.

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
- **The probe refusal (m9):** `if(AMINDS_SMP AND AMINDS_SUBSTRATE_PROBE) message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_SUBSTRATE_PROBE=ON is refused - the probe clears .bss again at EL2 and is not a sitting configuration; the two instruments are not combined (No Magic: a combination nobody sits is not offered)")`, beside the fault-test refusal. (ADR D11 in revision 1 said the two "may be ON together"; revision 2 refuses the combination.)
- **The hash-image refusal**, in the `AMINDS_BOARD_HASH` block next to the probe's: `if(AMINDS_SMP) message(FATAL_ERROR "R0535: AMINDS_SMP=ON with AMINDS_BOARD_HASH=ON is refused - the hash image's capture is parsed by a tool (ADR-0070) and the [SMP] lines would corrupt it") endif()`.
- **The sources**, after `add_executable` and beside the probe's `if`: `if(AMINDS_SMP) target_sources(aminds_rpi4_boot PRIVATE smp_rpi4.c smp_entry.S) set_source_files_properties(smp_rpi4.c PROPERTIES COMPILE_OPTIONS "-fno-lto") endif()` — with the comment the probe's has (why `-fno-lto`: R9-style object checks need real code).
- OFF: none of it is evaluated beyond the option declarations; no definition, no source, no banner text (I1).

### 2.8 Other edits

- `tests/check_pmu_confinement.sh` (Francesco's A-Q1 answer, 2026-10-09: "sì, aggiungi smp_entry.S alla whitelist"; **BL-2: three places, not one**, applied at Gate 3 when the file exists):
  1. `:15`: `ALLOWED="src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S"`, with a comment line above it naming the reason (ADR-0074 A-Q1; D3 step 10 mirrors ADR-0057 D2.5's `MDCR_EL2` clear on each released core);
  2. **the header, `:2-4`** (now false with a third file): "every PMU system-register access lives in src/hal/rpi4/am_pmu_rpi4.c, in boot.S or in smp_entry.S (R0535, ADR-0074 A-Q1: the secondaries' EL2 path mirrors boot.S's MDCR_EL2 clear), and nowhere else - least of all in src/machine, which is platform-independent by construction.";
  3. **the PASS message, `:30`**: `[PASS] every PMU register access is in am_pmu_rpi4.c, boot.S or smp_entry.S`.
  The FAIL message (`:25`, "they belong in am_pmu_rpi4.c") stays: it tells a violator in any *other* file where the code goes, which is still true. Nothing else in the script changes. R24 checks all three places and that the script passes; M33 and M33b mutate them.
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
 smp=3/3 wk=3/2/1 WARNING smp: core 2 fault esr=0x96000005 elr=0x<in smp_test_abort> far=0x0000001000000000 el=1 vec=4 benchmark=void WARNING smp: core 3 fault esr=0x5A000000 elr=0x<after hvc> far=0x<?> el=2 vec=8 benchmark=void
```

(`esr` 0x96000005 = EC `0x25` ("Data Abort exception taken without a change in Exception level", PDF p8642), IL, DFSC translation fault level 1 - the DFSC value is [inferred] from the architecture, its table not extracted; an implementation that sets `ESR.ISV` would give `0x97…`, still EC `0x25`: **a pass (m10)**. `0x5A000000` = EC `0x16`, IL, `imm16` 0.

**`el=2 vec=8` for core 3 is the pinned stub's prediction (C6):** the stub's `SCR_VAL` sets `SCR_EL3.HCE` (`armstub8.S:60,66`; written at `:123-124`), so `hvc #0` from EL1 is taken to EL2 and the **EL2** table records it. `el=1 vec=4` with `esr=0x02000000` (EC `0x00`, UNDEFINED at EL1, `HCE` = 0) would **contradict** ADR-0073 A2's stub reading; it is handled as a finding (§6.5 P4, §6.6, R-SMP-EL2TABLE).

The wake counts are a prediction too (m5): core 1 sees its own `eret` event, then core 2's and core 3's `sev` (≈ 3); core 2 sees its `eret` and core 3's `sev` (≈ 2); core 3 only its `eret` (≈ 1). The Event Register is one bit, so a later `sev` that arrives while an earlier event is still pending counts once: the values are upper bounds under the stub hypothesis, and K-SMP's `wk` is expected to read about `3/2/1` and then not change (P5, recorded).

### 3.3 The boot after the lines

Marker 5 and the rest of `kernel_main` are unchanged. The status line's other fields are untouched; ON images differ from OFF images in the three boot lines, the banner token and the field.

---

## 4. When something goes wrong

| what the capture shows | what it means | what follows |
|---|---|---|
| `G2` for all three, `estep=0`, `lstep=0`, `spin` = the entry address | **core 0's clean reached memory** (the word reads back as stored: the stub never clears its word, `armstub8.S:156-162`, so this does **not** show that nobody consumed it); and no secondary wrote a step marker. `estep=0` is also what a fault **before or at** the step-1 marker would leave (steps 0–1 are two instructions with no vector yet). Either the cores are not waiting on the spin table (H-A false), or they never reached the stub's loop (H-D), or they took the word and died before step 1 | **P1 fails**; stop at Gate 4; diagnosis = this line + the spin read-back; research the firmware (R0533 §2.1 hypotheses) |
| `G2`, `estep` = 1…18 | the core arrived and stopped at that step. 1: `VBAR_EL2` write; 2–6: a read trapped (`CPTR_EL3` / `ACTLR_EL3`); 7: the `CPUECTLR` write trapped or hung (`ACTLR_EL3.CPUECTLR` = 0); 8–11: an EL2 write; 12: the `CPACR_EL1` write (`CPTR_EL3.TCPAC`); 13–14: the drop; 15: the `fpcr` proof - **trapped** (a `CPACR_EL1.FPEN` trap is recorded by the EL1 table, `fault=early:` with EC `0x07` in `esr`, `el=1,vec=4`; a `CPTR_EL2.TFP` trap goes **to EL2** and is recorded by the EL2 table, `el=2,vec=8`) or **hung** (`CPTR_EL3.TFP` = 1: a trap to EL3, which has no vector the project wrote - a hang named by the marker, **[inferred]**: `VBAR_EL3` is UNKNOWN); 16–18: the join | **P1 fails** for that core; the register row of the named step is a finding; Gate 3 does not "fix" a firmware fact — the step is made conditional or the design revised at a new Gate 2 |
| `G2` with `fault=early:…` | the core took an exception before the join; `vec`/`esr`/`el` say which | as above; the EL2 or EL1 vector worked |
| `G2`, `lstep` ≥ 19, `fault=late:…` or `none` | stopped after the join (cacheable) | as above |
| `G1` with `hyp=-BC`, `AB-`, … | arrival, but the stub hypothesis is wrong in one respect (B: not EL2; C: MMU/caches on or DAIF unmasked) | P2 finding; P1 requires `A` and `B`; `C` false is a finding, not a failure |
| `G1` with `fp=BAD` | the proof ran but `FPEN`/`TFP` did not read back as written, or the proof did not run | P1 fails for that core; (`l_fp_ok` is set only after `mrs fpcr` executed) |
| `G1` with `join=BAD` | `SCTLR_EL1` M/C/I not all set, or `TTBR0` differs from core 0's | P1 fails |
| `G1` with `stk=BAD` | the stack pattern did not round-trip, or `sp` is not this core's top, or the canary is gone | P1 fails; a stack or coherency finding |
| `G3` | the spin word was non-zero before the release | not released; **P1 fails**; a surprise about the firmware (R0534 V12 saw zero) |
| `G4` | the release was refused at run time (MMU/cache off, or twice) | an ordering defect in the build; never expected in a good image |
| `G5` | core 0 faulted (Q2): the board stopped | the line is the diagnosis; **a finding in any image**, the capture is kept |
| boot 3, core 3: `esr>>26 == 0x00`, `el=1`, `vec=4` instead of `0x16`, `el=2`, `vec=8` | `SCR_EL3.HCE` = 0: `hvc` is UNDEFINED at EL1; **P4 passes, but it is a finding against R-SMP-STUB and ADR-0073 A2** (the pinned stub sets `HCE`) | the EL2 table is then **unproven on silicon**; R-SMP-EL2TABLE names who proves it (ADR Register) |
| no `[SMP]` line at all after marker 4 in an ON capture | core 0 hung inside the release (a silent stall: the vectors would have printed a fault) | a defect; the last printed marker + the secondary-side evidence is nil: reproduce under the structural check; treat as a Gate 3 bug |
| boot 3 prints no WARNING | the fault path did not report (the handler, the latch, or the test did not run) | P4 fails; Gate 3 bug in the report path |
| `pmu=void` or `ratio` collapses in boot 2 | core 0 is disturbed by idle secondaries | P6 finding: recorded, bounded by the layout lottery; the substrate is not recommended as is |

---

## 5. Host-side validation (Gate 3 builds, Gate 4 runs)

### 5.1 I1 — shipped images byte-identical

`releases/R0535_Secondary_Release/tests/host/offbuild_identity.sh` (R0534's, adapted): *before any edit* (Gate 3's first step) build from the **base tree** (the commit Gate 3 starts from; at the time of writing `768b55ed`), with `AMINDS_IMAGE_NAME=r0535-identity` and fixed build directories `build-r0535-id-plain` / `build-r0535-id-ks`: the **plain** configuration with `-DCMAKE_C_FLAGS=-Wno-error=unused-function` (the waiver R-PLAIN-WERROR requires at the base) and the **Kickstart bench** configuration (`-DAMINDS_KICKSTART_ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom`, **required**: a missing ROM fails the script, it does not skip), and record `sha256sum` and size of each `kernel8.img` and `.elf` in `baseline_hashes.txt`. After the edits rebuild both **in the same directories (removed first), the plain one without the waiver** (edit §2.6.5 makes it build), and require equality with the baseline. The other configurations are not hashed; `boot.S` has no diff at all (R8) and R7 below covers the generated build files. Require too that neither OFF configure's generated build files (`Makefile`, `*.make`, `*.cmake`, `CMakeCache.txt`, `build.ninja`, `*.txt`) name `smp_rpi4` or `smp_entry`. The equality is against the base **at the same image name** (the name is embedded). **Grade (m2):** the hashes *show* identity for these two configurations only; for the others OFF identity is *argued* (edit 5 is code-generation-neutral, edits 1–4 vanish in the preprocessor, `boot.S` has no diff, R7 on the generated build files) and graded **[inferred]**. If the hashes differ, the first suspect is a `__LINE__`/`__FILE__` user: none exists in `src/hal/rpi4` at the base (`grep -rn "__LINE__\|__FILE__" src/hal/rpi4` is empty; `_Static_assert` strings are not lines), so a difference is a real difference.

### 5.2 The structural check, `tests/check_smp_release.sh`

Source-level on comment-stripped text and on `gcc -E -x assembler-with-cpp` output (the macro `AMINDS_SMP_FAULT_TEST` undefined and defined), plus object-level rules on `smp_rpi4.c.obj` (built `-fno-lto`) and on a K-SMP ELF, when the cross toolchain is present (**stated SKIP** if not, never a silent pass; R0534's convention). **C3, revision 2:** the object-level rules (R2, R3, R6, R19) are run at **Gate 3 on the objects of the real K-SMP and K-SMP-FAULT builds** (the project's own build, `-O3`), not only on a scratch compile, because they are fragile under optimisation exactly where the code is correct; a **SKIP of any of them is not accepted at Gate 4** (the machine that builds the images has the toolchain; a SKIP in the Gate 4 log is a Gate 4 failure); `SMP_ROOT` selects the tree (the mutation runner points it at a scratch copy). Rules, each a `[PASS]`/`[FAIL]` line:

| rule | statement |
|---|---|
| **R1** | `smp_rpi4.c/.h`, `smp_layout.h`, `smp_entry.S` include nothing under `aminds/` (text `aminds/` occurs nowhere in them); `smp_rpi4.c` includes only `<stdint.h>`, `<stddef.h>`, `"uart0.h"`, `"smp_layout.h"`, `"smp_rpi4.h"`; `smp_layout.h` includes nothing |
| **R2** | *(source)* `smp_release_core` carries `__attribute__((noinline))` and is called from exactly one place (`smp_rpi4_release_all`'s loop), so the loop cannot unroll it; *(object)* in `smp_rpi4.c.obj` there is exactly one `sev`; the instruction before it is `dsb sy`; within the two before that is `dc cvac`; within the three before that is a `str` — in that order |
| **R3** | *(source)* the target form of `smp_fetch` is **exactly one `__asm__ volatile` statement** whose template holds `dc civac`, `dsb sy`, `ldr` in this order and nothing else, and no `ldr` of a record or spin word occurs in `smp_rpi4.c` outside it; the host form (under `SMP_HOST_SEAM`) is `smp_dc_civac`, `smp_dsb_sy`, `smp_rd64` in that token order and `smp_rd64(` occurs exactly once in the file; *(object)* every `dc civac` is **immediately** followed by `dsb sy` and then an `ldr` from the same base register |
| **R4** | in `smp_entry.S` (preprocessed, both variants) the only `bl`/`blr`/`br` is one `bl smp_core0_fatal`, inside the region `smp_core0_fault:`…`smp_core0_fault_end:`; every `b`, `b.<cond>`, `cbz`, `cbnz`, `tbnz` target is a label defined in the file |
| **R5** | `dc isw`, `dc csw`, `dc cisw` occur in `src/hal/rpi4/` only in `mmu.c` |
| **R6** | *(object, ELF)* `smp_vectors_el1` and `smp_vectors_el2` are 2 KiB aligned; the `mov w15,#k` of slot k sits at table `+0x80·k` for k = 0…15 in both; the preprocessed source has exactly 16 `SMP_SLOT` expansions per table and the macro begins `.balign 0x80` |
| **R6b** | in the regions `smp_fault_el2`…`smp_fault_el1` and `smp_fault_el1`…`smp_core0_fault` no `sp`, `stp`, `ldp`; each ends in `b smp_halt`; each reads its own EL's `esr`, `elr`, `far`, `spsr`; the region `smp_core0_fault`…`_end` has `mov sp, x5` before the `bl` and no other use of `sp` |
| **R7** | in `kernel_main` (comments stripped) the calls appear, each exactly once and each under `#ifdef AMINDS_SMP`, in the order `marker("3` … `smp_rpi4_core0_vectors();` … `mmu_enable();` … `marker("4` … `smp_rpi4_release_all();` … `marker("5` |
| **R8** | `mmu.c`, `mmu.h`, `boot.S`, `link.ld`, `uart0.c`, `uart0.h` are byte-equal to the base (`git diff --quiet <base> -- …`, the base from `tests/host/base_commit.txt`); none of `MAIR_VALUE`, `TCR_VALUE`, `g_level1`, `build_tables`, `mmu_enable` occurs in the new files |
| **R9** | in `smp_entry.S`'s main path, from `smp_secondary_entry:` to `smp_joined:` every `str`/`ldr` base is `x20` (stores) or `x0` (the parameter loads) and none uses `x26`; from `smp_joined:` to `smp_idle` end every record access uses `x26` or `sp` and none uses `x20`; the `msr sctlr_el1` preceded by `orr x0, x0, x1` with `x1` = `SMP_SCTLR_MCI` is followed only by `isb` before `smp_joined:` |
| **R10** | in the main path before `eret`: exactly one `msr cpacr_el1`, preceded by `orr xN, xN, #(3 << 20)`; exactly one `msr cptr_el2`, preceded by `bic xN, xN, #(1 << 10)`; exactly one `mrs … fpcr`, after `smp_at_el1:` **and before the `STEP_E 16` marker** (so the proof is recorded as step 15, C2/G1-6); no other write to `cpacr_el1`/`cptr_el2` anywhere in `src/hal/rpi4/` (so `boot.S` is not given one) |
| **R11** | exactly one `msr s3_1_c15_c2_1`, preceded in order by `tbnz xN, #6` (skipping it) and `orr xN, xN, #0x40`; no `mov xN, #0x40` |
| **R12** | exactly one `msr hcr_el2`, whose register was set by `mov xN, #0x80000000` on the previous instruction (not by any `mrs`); `bic …, #4` precedes `msr cnthctl_el2` and `msr cntkctl_el1`; `bic …, #(3 << 5)` precedes `msr mdcr_el2` |
| **R13** | `smp_entry.S` names none of `uart0`, `am_pmu`, `kernel_main`, `mmu_enable`, `build_tables`, `__bss_start`, `__bss_end`, `_stack_top` (no `.bss` clear, no UART, no PMU) |
| **R14** | from `smp_idle:` the loop is `wfe`, `ldr`, `add … #1`, `str`, `b smp_idle`; no `wfi`, no `sev` anywhere in the file |
| **R15** | `sev` occurs in the new files only in `smp_rpi4.c` (once); `hvc` and the `movz x1, #0x10, lsl #32` occur in `smp_entry.S` only between `#ifdef AMINDS_SMP_FAULT_TEST` and its `#endif` — the preprocessed file without the macro contains neither, and a K-SMP ELF (built without it) contains no `hvc` |
| **R16** | *(source)* every `smp_wr64(` call's first argument is `SMP_SPIN_WORD(`…, an `&g_smp_param.` field, or `SMP_STACK_BASE(`…; `g_smp_rec` occurs only in its definition and inside `SMP_REC_EARLY`; no `memset`/`memcpy`/assignment targets it |
| **R17** | the poll loop of `smp_release_core` contains the compare against `tmo` (source); `SMP_TIMEOUT_DIV` is 100 (header); `tmo` is derived from `smp_rd_freq()` |
| **R18** | CMake: `AMINDS_SMP` and `AMINDS_SMP_FAULT_TEST` default OFF; the fault-test-without-SMP refusal, the hash-image refusal and the probe refusal (m9) exist and **fire** (a scratch configure with each combination exits non-zero when the cross toolchain is present); `smp_rpi4.c` carries `-fno-lto`; ` smp=on` is appended to `_img_cfg` **above** the freeze (line order) |
| **R19** | `msr sp_el1` is preceded in the main path by `add xN, xN, x22, lsl #SMP_STACK_SHIFT` and `add xN, xN, #SMP_STACK_SIZE`; `SMP_STACK_SIZE == 1 << SMP_STACK_SHIFT`; *(ELF)* `g_smp_stack` is 49,152 bytes, 64-aligned; `g_smp_rec` 1,536 bytes, 256-aligned; `g_smp_param` 64 |
| **R20** | `smp_rpi4.h` compiles (host `cc -std=c17 -Wall -Wextra -Werror`) with every offset `_Static_assert` — the record layout and the assembly's offsets are one table |
| **R21** | in each fault slot of `smp_entry.S` the `valid` store is the last store before `b smp_halt` (late path: `state` ← FAULT after it) and a `dsb sy` precedes each of them |
| **R22** | the `str … [x26, #SMP_L_STATE]` of JOINED is immediately preceded (after the `mov`) by `dsb sy`, and no store follows it before `smp_idle` (or the test block) |
| **R23** | the root `CMakeLists.txt` registers `smp_release_check` and `smp_release_unit` (ctest) and the `verify` target runs both |
| **R24** | `tests/check_pmu_confinement.sh`'s `ALLOWED` is exactly `src/hal/rpi4/am_pmu_rpi4.c src/hal/rpi4/boot.S src/hal/rpi4/smp_entry.S`; **its header (`:2-4`) and its PASS message both name `smp_entry.S`** (BL-2: neither may keep the two-file text); and `bash tests/check_pmu_confinement.sh` passes on the tree |
| **R25** | `tools/check_rpi4_driver_syntax.sh` contains the three passes of §2.8 and passes |
| **R26** (C1, §16.3) | the four copied constants equal their sources, parsed from the sources themselves: `SMP_SCTLR_EL1_INIT` = the literal of `ldr x0, =…` that precedes `msr sctlr_el1, x0` in `boot.S` (`:106`); `SMP_SPSR_EL1H` = the immediate of `mov x0, #…` that precedes `msr spsr_el2, x0` (`:110`); `SMP_SCTLR_MCI` = the OR of `1<<n` of `SCTLR_M`, `SCTLR_C`, `SCTLR_I` in `mmu.c` (`:64-66`); `SMP_STACK_SIZE` = the `. = . + 0x…` before `_stack_top` in `link.ld` (`:93`); **and** `smp_entry.S` contains none of the literals `0x30D0`, `0x3C5`, `0x1005`, `16384` and uses the four macro names (the listing uses the macro, not a copy of its value) |
| **R27** (C2, I3) | in `smp_fault_el1`: exactly one `mrs x7, sctlr_el1` followed by exactly one `tbnz x7, #2, smp_fault_el1_late`; between the label and `smp_fault_el1_late` every store targets `SMP_E_F_*` (and only `x1`-based, no `#SMP_LATE_OFF`); after `smp_fault_el1_late:` the first instruction advances `x1` by `#SMP_LATE_OFF` and every store targets `SMP_L_*`; `smp_fault_el2` stores only `SMP_E_F_*` |
| **R28** (m8) | `smp_core0_fault:` begins with the one-shot guard in this order: `adrp`/`add` of `g_smp_c0_faulted`, `ldr xN, [x5]`, `cbnz xN, smp_halt`, `mov xN, #1`, `str xN, [x5]`, all before the first `mrs …, esr_el1`; `g_smp_c0_faulted` is defined once in `smp_rpi4.c` |

### 5.3 The unit test, `releases/R0535_Secondary_Release/tests/host/test_smp_rpi4.c`

Compiled with the host `cc`, `-DSMP_HOST_SEAM`, including `smp_rpi4.c` (so it exercises the **host form** of `smp_fetch`; the target form, one `asm volatile` block, is covered by R3 on the real objects); fakes for every seam of §2.5 and for `uart0_puts`, `uart0_tx_flush` (output into a buffer; `smp_halt_forever` `longjmp`s back). Memory is a fake: addresses below `0x1000` are a fake low-memory array (the spin words), all others are the real host arrays `g_smp_rec`, `g_smp_param`, `g_smp_stack`. Every seam call appends to an **event log**. A fake secondary is a callback run by the fake `smp_sev` (and optionally later by the fake counter) that fills the record as the assembly would (distinct synthetic values per field, so a printed field cannot be mistaken for its neighbour). The counter advances by 1 tick per read unless a case says otherwise; every test runs under `timeout 20` (a hang = a failure; this is what kills an infinite timeout). Cases:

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
- `tests/check_pmu_confinement.sh`: passing, with its allow-list, header and PASS-message change (R24).
- `tools/check_rpi4_driver_syntax.sh`: passing, with its three new passes (R25).
- `tests/check_reference_frozen.sh`: passing.
- The host `verify` ends `rc 0`, **in the Release configuration** (R-DEBUG-DENISE-MEMCMP: the Debug build fails a frozen R0526 check at the base; not this release's and not touched).

### 5.5 No machine-visible change — shown, not asserted

(a) I1: the shipped bytes are identical; (b) the set of files the release changes, intersected with the files the host libraries and tests compile — `src/machine/`, `src/hal/*.c` outside `rpi4/`, `include/aminds/`, `tests/` other than `check_smp_release.sh` and `check_pmu_confinement.sh`'s one word, `reference/` — is empty (`tests/host/untouched_set.sh`, from `git diff --name-only` against the base); (c) `reference/` untouched (`check_reference_frozen.sh`); (d) the host `verify` passes. The Perceptual Oracle at ε = 0 and the barrier-hash comparison are **not rerun**: the milestone's rule ("where it touches what the machine computes") is not engaged, and Manifest §15.7/§23.3 is met by absence in the shipped image. With the option ON, core 0's boot is perturbed (three waits, three lines, three `dc`/`dsb` sequences, one `msr vbar_el1`) and nothing the machine computes changes; the ON images are measurement images, not shipped ones.

### 5.6 Mutants — the checks must fail on each

**53 mutants** (revision 1's 37, plus M5b, M33b and M36–M49), **each of the 29 rules has at least one** (R1 M32; R2 M1–M4, M49; R3 M5, M5b, M48; R4 M6–M8; R5 M19; R6 M9, M9b; R6b M27; R7 M13; R8 M31; R9 M17, M18; R10 M10, M11, M46; R11 M14; R12 M15, M22; R13 M6, M7, M16; R14 M20, M21; R15 M26; R16 M36; R17 M12; R18 M30, M34, M47; R19 M23; R20 M37; R21 M29; R22 M28; R23 M38; R24 M33, M33b; R25 M39; R26 M40–M43; R27 M44; R28 M45; revision 1 claimed this and it was false for R16, R20, R23, R25: C2). `tests/host/mutate_smp.sh` (R0532/R0534's pattern: copy the tree to a scratch directory, apply one edit, run the named check(s), require a non-zero exit, discard; the unmutated copy must pass first; an edit whose anchor is not found is an **error of the runner** — exit 2 — never a pass):

| mutant | change | caught by |
|---|---|---|
| M1 | delete `smp_dc_cvac(w)` in `smp_release_core` | R2, T1 |
| M2 | delete the `smp_dsb_sy()` before `smp_sev()` | R2, T1 |
| M3 | swap `smp_dsb_sy()` and `smp_sev()` | R2, T1 |
| M4 | delete `smp_sev()` | R2, T1 |
| M5 | delete `dc civac, %1\n\t` from the target form of `smp_fetch` | R3 |
| M5b | delete `smp_dc_civac(a)` from the host form of `smp_fetch` | R3, T1 |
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
| M33b | restore the guard's PASS message (or its header `:2-4`) to the two-file text, `ALLOWED` kept | R24 (BL-2) |
| M34 | drop `-fno-lto` from `smp_rpi4.c` | R18 |
| M35 | remove the pre-check (`smp_fetch(w)` and its branch) | T2 |
| M36 | add `smp_wr64((uintptr_t)&g_smp_rec[0], 0)` to `smp_rpi4_release_all` (a store into a record line) | R16 |
| M37 | change one `SMP_E_*` offset in `smp_layout.h` (e.g. `SMP_E_MIDR` 0x18 → 0x20) | R20 |
| M38 | delete the `add_test(NAME smp_release_unit …)` from the root `CMakeLists.txt` | R23 |
| M39 | delete one of the three passes from `tools/check_rpi4_driver_syntax.sh` | R25 |
| M40 | change `SMP_SCTLR_EL1_INIT` in `smp_layout.h` (e.g. `0x30D00801`) | R26 |
| M41 | change `SMP_SPSR_EL1H` in `smp_layout.h` (e.g. `0x3C4`) | R26 |
| M42 | change `SMP_SCTLR_MCI` in `smp_layout.h` (e.g. `0x1001`) | R26 |
| M43 | change `SMP_STACK_SIZE` and `SMP_STACK_SHIFT` together in `smp_layout.h` (e.g. 32768 / 15) | R26 |
| M44 | delete the `tbnz x7, #2, smp_fault_el1_late` from `smp_fault_el1` | R27 |
| M45 | delete the `cbnz x6, smp_halt` of the one-shot guard | R28 |
| M46 | move `mrs x25, fpcr` after the `STEP_E 16` block | R10 |
| M47 | drop the probe refusal (`AMINDS_SMP` with `AMINDS_SUBSTRATE_PROBE`) | R18 |
| M48 | split the target `smp_fetch` into separate `asm volatile` statements | R3 |
| M49 | delete `__attribute__((noinline))` from `smp_release_core` | R2 |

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
- **P4 — fault policy (boot 3).** Core 1's `G1` line is clean. Core 2 produces `W1` with `esr>>26 == 0x25`, `far=0x0000001000000000`, `el=1`, `vec=4` (the full `esr` is compared to the expectation `0x96000005`; a different low field is a finding). Core 3 produces `esr>>26 == 0x16`, `el=2`, `vec=8` - **the pinned stub's prediction** (`SCR_VAL` sets `HCE`: `armstub8.S:60,66`, written at `:123-124`; the EL2 table works on silicon) - **or** `esr>>26 == 0x00`, `el=1`, `vec=4` (`HCE` = 0: UNDEFINED at EL1). **Both pass P4, but the second is a finding against R-SMP-STUB and ADR-0073 A2** (`el=1 vec=4` contradicts the stub reading): it is recorded as such, and R-SMP-EL2TABLE (ADR Register) names who proves the EL2 table on silicon by another means. The outcome is recorded as the observation of `HCE`. An `ESR.ISV` form of core 2's value (`0x97…`) is still EC `0x25` and passes (m10). The `W1`s are on **every status line from the second one onward** and the status lines continue to the end of the capture (the machine kept running). A missing `W1` fails P4.
- **P5 — idle (recorded, not a pass condition: m5 - it cannot fail).** In boot 2 the three `wk` values are tabulated per status line. **Prediction:** about `3/2/1` (one `eret` event each, plus core 1 and core 2 the later cores' `sev`s; the Event Register is one bit, so the values are upper bounds) and **constant from the fourth status line onward**. A growing count is a **finding** (spurious wake-ups are permitted by the architecture; the cause is attributed - a timer event stream, an interrupt that reaches the core, an unexpected `sev`), not a fail.
- **P6 — core 0 unaffected.** Boots 1, 2 and 3 each reach the Kickstart stage and print at least 30 status lines, with no `pmu=void` and no `health=query-failed` that boot 1 does not also show. **The benchmark comparison is recorded, not a pass condition:** per boot, the median and the range of `ratio`, and of `cyc/inst`, `brmis`, `l1d` per window (`pmu:`), for K-SMP and K-SMP-FAULT against K-OFF; equal `inst` per window with `cyc` differences attributed by `brmis` (R0532 A2's P3 rule) is the expected reading; a median `ratio` difference above 1 point or a `cyc/inst` difference above 2 % is reported as a candidate effect and bounded by the layout lottery (≈ 6.3 %, R0460) — this **bounds**, it does not prove; R0536 measures inside one image.
- **P7 — grammar.** Each capture passes `check_log_grammar.sh`.

### 6.6 What each outcome means

- **P1 holds, P2–P7 hold:** the park-and-release protocol is confirmed on silicon; the substrate (release, EL2 sequence, join, FP, vectors, fault policy) works; R-SMP-STUB, the ADR-0073 row, R-PROBE-TRAP (writes) and R-PROBE-TCPAC close; R0536 may start from idle cores that are an observation.
- **P1 fails, with step markers:** R0535 stops at Gate 4. The `G2` lines are the diagnosis (§4); nothing else in the image is affected (core 0 continued). A revised release is a new Gate 2 for the affected step, not a Gate 3 patch.
- **P1 holds, P4 passes with `HCE` = 0:** the release and the fault policy work for the EL1 table; the EL2 table is unproven on silicon and the stub reading is wrong in one respect - a finding against R-SMP-STUB / ADR-0073 A2, owner R-SMP-EL2TABLE.
- **P1 holds, P4 fails:** the release works and the fault report does not: a Gate 3 bug in the vectors or the latch; the substrate's *policy* (a) is unproven on silicon until a repeat.
- **P1 holds, P6 shows an effect:** the idle cores are not free; recorded with the figures; **not** a go/no-go (that is R0538's). It makes R0536's in-image measurement more important, not less.
- **P2 findings** (e.g. `hyp=AB-`, `smpen=set`, `x0` ≠ 0, `hcr_el2` ≠ 0): updates to the stub hypothesis; if they contradict a design assumption (ADR D3), Gate 4 says so and the ADR is amended before anything ships on it.

### 6.7 The timeout and arrival-time measurement

`arr_us` (the secondary's own `CNTPCT_EL0` at the join, minus core 0's `t0` before the store) and `seen_us` (core 0's poll observing it) are printed for each core. They are the first measurement of the arrival latency, with the pipeline-scale error of unordered `cntpct` reads (m6, §2.5); Gate 4 tabulates them. **R-SMP-TIMEOUT:** if any `arr_us` exceeds 2,000 (a fifth of the 10 ms timeout) the timeout is revisited at Gate 4 (the margin G0 §3.5 claimed was 100×); the 2 s fault delay is checked against the first status line's time.

---

## 7. Acceptance (Gate 4)

| id | criterion | evidence |
|---|---|---|
| A1 | I1: OFF images byte-identical (plain **and** Kickstart bench, ROM present — required); the other configurations covered by R7/R8, not by hash; Gate 4 states which sitting benchmarked a tree equal to the base's source (boot 1's image *is* the base's image) | `offbuild_identity.sh`, hashes |
| A2 | `check_smp_release.sh` R1–R28 and R6b (**29 rules**) pass; the object rules (R2, R3, R6, R19) run on the objects of the real K-SMP and K-SMP-FAULT builds at Gate 3 and **are not SKIPped at Gate 4**; all **53 mutants** (M1–M35, M5b, M9b, M13b, M33b, M36–M49) fail it or the unit test | their logs |
| A3 | `test_smp_rpi4.c` T1–T18 pass | its log |
| A4 | `check_rpi4_boot_image.sh` passes on OFF, K-SMP and K-SMP-FAULT; `check_rpi4_driver_syntax.sh` and `check_pmu_confinement.sh` pass | `verify` logs |
| A5 | host `verify` rc 0 (Release); `untouched_set.sh` empty intersection; `check_reference_frozen.sh` passes; the R0534 checks unedited and passing | logs |
| A6 | the sitting: P1–P7, the outcomes of §6.6 stated, the P2 table, the P6 comparison, the §6.7 measurements | `tests/target/` captures; `docs/gate4_board_sitting.md` (Gate 4 writes it with the run sheet) |
| A7 | the register rows of ADR-0074 updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` at the freeze: R-SMP-STUB and ADR-0073's row closed **only if P1 holds**; R-PROBE-TRAP/TCPAC closed with the readings; R-PROBE-FRAGMENT, R-0008-D25, R-PLAIN-WERROR recorded as done; R-SMP-ASYNC, R-SMP-STACKSIZE, R-SMP-FP0 (owner by A-Q3), R-SMP-FLIP, R-SMP-TIMEOUT, R-SMP-COMMENTS, R-SMP-MAPCOUPLE, R-SMP-EL2TABLE (only if `HCE` = 0 is observed, else closed unopened) opened | the freeze commit |
| A8 | every committed capture passes the grammar check and contains no stub or firmware byte (the `[SMP]` lines print the project's own records and the registers' values, not the stub's code) | the logs |

## 8. Out of scope

Any machine work on a secondary; printing from a secondary; C on a secondary; the GIC and any interrupt unmasking (R0539); the barrier and its measurement (R0536); the line profile (R0537); the prefetch fields (Q7, "misurare prima"); lifting `-mgeneral-regs-only` (*SIMD Paths*) and enabling FP/SIMD on core 0 (R-SMP-FP0: **deferred by Francesco's narrowing; its owner is A-Q3's** - inside SMP Substrate with the release that flips the default (recommended), or *SIMD Paths* on his word); flipping `AMINDS_SMP` on by default (R-SMP-FLIP); any change to `boot.S`, `mmu.*`, `link.ld`, `reference/`; the probe fragment's deletion (D11); the Debug build's R-DEBUG-DENISE-MEMCMP; the formal concurrency model and `LDAR`/`STLR` (R0536's Gate 0).
