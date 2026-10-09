# ADR-0074 (R0535) — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (rule 13: new architecture and CPU state), blind, on 2026-10-09 against Gate 1 at `48c0933e`. Recorded verbatim (the reviewer has no Write tool).

---

# Gate 2 Architecture Review: R0535 Secondary Release (ADR-0074, PROPOSED)

**Model in force: Opus (Opus 5.5, `claude-opus-5-5`).** R0535's Gate 0 classified the release as genuinely new architecture and new CPU state, so Gates 2–4 run on Opus (Gate Model Policy rule 13). The Machine Timing design-phase override does not apply here. No fallback was observed. The review is blind: I checked every claim against the tree at `48c0933e`, the stored excerpts and the primary documents. This is a recommendation for Francesco's approval. It is not a gate-pass.

## Verdict: PASS WITH CONDITIONS

The engineering is sound. I found no correctness or safety defect in the release protocol, the EL2 sequence, the MMU join, the vectors or the fault test. There are three BLOCKING findings, all in the documents and none needing a design change:
- **BL-1:** a citation that does not carry its claim (§6.4).
- **BL-2:** an approved specification sentence changed without being named in Amends.
- **BL-3:** a ratification stated more broadly than Francesco gave it, plus a milestone-scope move nobody named.

All three must be closed in a Gate 1 revision **before ratification (A-Q2), and so before Gate 3**. Conditions C1–C12 are binding on that revision or on Gate 3 as marked.

## What I ran

- **`verify_quotes.sh`:** 127 checks, "ALL QUOTATIONS PRESENT". This proves the quotes are present, not that they carry the claims (BL-1).
- **The stub:** I fetched `raspberrypi/tools` `fc0e73c1…/armstubs/armstub8.S` into my scratchpad. sha256 `af6ed222…f9bf8`, 241 lines, matching the pin. `verify_stub_fc0e73c_r0535.sh` printed "R0535 STUB FRAGMENTS VERIFIED". I read the whole stub:
  - `SCR_VAL` = RW|HCE|SMD|RES1|NS (`:59-66`): `HCE` is set and there is no `EA` bit.
  - `ACTLR_EL3` = bits 0,1,4,5,6 (`:68-69`, `:127-128`).
  - `CPTR_EL3` = `0x33ff` (`:119-120`).
  - `CPUECTLR_EL1` is written whole as `0x40` (`:131-132`).
  - `setup_gic` runs on every core and enables the GIC CPU interface (`:213-236`).
  - `spin_cpu3` overlays `stub_magic`/`stub_version` (`:188-201`).
  - The stub writes no `HCR_EL2`, `MDCR_EL2`, `CPTR_EL2`, `VBAR_EL2/EL3` or `SP_EL2`.
- **The listing:** I extracted the normative `smp_entry.S` and `smp_layout.h` from SPEC §2.2/§2.4 and assembled them with `aarch64-none-elf-gcc 15.2 -mcpu=cortex-a72 -mgeneral-regs-only`, linked against stand-in symbols. Results:
  - Section sizes are `.text.smp` 1,044 / 1,112 bytes (with the fault test) and `.text.smp_vec` 4,096. These are exactly the spec's numbers.
  - Both tables are 2 KiB aligned (`0x80800`, `0x81000`), and slot k sits at +0x80·k (slot 8 at +0x400 in both).
  - The boot-image FP/SIMD regex finds nothing.
  - `check_pmu_confinement.sh`'s stripping gives 4 `mdcr_el2` references (G1-9 confirmed).
- **DDI 0487 M.d**, read from the PDF with pdfminer under `python3 -I`:
  - PDF p8586–8588: the full `MSR CPACR_EL1` pseudocode.
  - p8642: the ESR EC table, rows `0b100000`–`0b100110`.
  - p7266: the D1.7.1.4 WFE wakeup list.
  - p331: B2.11 rules 1 and 2.
- **Not done:** no host `verify` and no build of `smp_rpi4.c`, which does not exist yet.

## 1. What is genuinely new

1. **The first project code on cores 1–3.** Cores leave the firmware's spin table through a new entry that does not go through `_start`. `boot.S`'s park loop stays.
2. **The first multi-agent shared-memory protocol** in the project, between a cached agent (core 0) and agents whose MMU is off and whose accesses are therefore Device-nGnRnE. These are mismatched attributes under B2.11, handled by software cache maintenance.
3. **New per-PE CPU state written by its owner:** an EL2 configuration on each secondary (`HCR_EL2` written whole, `CNTHCTL`/`CNTKCTL` event streams, `MDCR_EL2`, `CPTR_EL2.TFP`, `CPACR_EL1` written at EL2, `SMPEN` set only if clear), a drop to EL1, and an MMU join onto core 0's live translation regime.
4. **The first exception vectors in the project**, an EL2 table and an EL1 table, with fault policy (a). Core 0 also gets `VBAR_EL1` and a `FATAL` stop in ON images.
5. **FP/SIMD enabled** (`CPACR_EL1.FPEN` = `0b11`) on cores 1–3 only.

R0534's diagnostic EL2 fragment was a read-only precedent for item 3 on core 0. Items 1, 2, 4 and 5 have no precedent in `CPU_MILESTONE_STATE.md` or any later milestone file. Escalation was warranted and I do not re-litigate it.

## 2. Priority order (Manifest v2.1 §7.3; scanline determinism above it)

The invoking template lists the v1.3 order. The governing order since 2026-09-29 is v2.1's, with Performance third, and I use that.

- **Scanline determinism (§4.4):** untouched. Secondaries touch no machine state (I6, R13), and OFF images are byte-identical (I1). In ON images core 0's wall-clock time is perturbed, but no machine value changes.
- **Historical Fidelity:** engaged only as real-time (R-DN6). ON images only, and measured at P6.
- **Architectural Correctness:** this is the core of the release, and the design passes (§5 below).
- **Performance:** shipped images are unchanged. The ON-image cost is bounded across images (P6) and measured inside one image by R0536.
- **Maintainability:** one real weakness. Constants copied from `boot.S`, `mmu.c` and `link.ld` are not tied to their sources (C1).
- **Reproducibility:** OFF identity is checked by hash for two configurations. For the others it is argued, not proved (minor note m2).

## 3. Boundaries

| Boundary | Finding |
|---|---|
| §14.2 Layer Responsibility / §14.3 No Leakage | OK. All new files are in `src/hal/rpi4/` and include no `aminds/` header (R1, I8). `main.c`'s additions name only `smp_rpi4_*`. |
| §14.4 HAL / ADR-0008 | Touched. A new boot path is added inside the directory boundary. ADR-0008's deferred interface is already discharged, and no machine consumer is created. The annotations are needed (Amends 1–2) and the list is incomplete (BL-2, C9). |
| §15.6 State Ownership | OK. Each secondary writes only its own EL2/EL1 registers. Each record line has one writer and one attribute (I3, verified against the listing). The spin words pass from the firmware to core 0 by protocol. Core 0 owns `.bss`, the canaries and `g_smp_param`. |
| §16.2 Component Isolation | OK. The secondaries' call graph is empty (R4). |
| §16.3 No Hidden Coupling | Touched three times. (a) `SMP_SCTLR_EL1_INIT`, `SMP_SPSR_EL1H`, `SMP_SCTLR_MCI` and `SMP_STACK_SIZE` are second copies of `boot.S:106,110`, `mmu.c:64-66` and `link.ld:93`; the listing even hard-codes `movz #0x0800 / movk #0x30D0` instead of using the macro (C1). (b) The release and the fault test depend on `mmu.c`'s map (0xC0 is Normal WB IS; `g_level1[64]` is invalid; VA_BITS = 39), and R8 protects this only within this release (C11). (c) The `check_pmu_confinement.sh` rule, which is explicit (A-Q1). |
| §6.3 / §28.3 | A new ADR is required, and ratification comes before any code. The ADR says so. |

## 4. ADR determination

**ADR-0074 is required**, under §28.3 ("an architectural decision modifies existing boundaries", `Manifest_v2.1.md:2739`) and the milestone's standing constraint (`SMP_SUBSTRATE_MILESTONE_STATE.md:84-86`). The draft has a proper problem statement, 13 alternatives that were actually weighed, consequences and a register. **R-PROBE-FRAGMENT (owner: this Gate):** Gate 2 records **keep OFF, unchanged**, as Francesco answered for Q5, with the deletion trigger as stated in D11.

## 5. The eight checks

### 5.1 Release protocol — correct

**Core 0's side:**
- `str` of the entry address, then `dc cvac` to PoC, then `dsb sy`, then `sev`.
- The clean is needed. The waiter's load is Device-nGnRnE (D8.2.12.1), and core 0's write-back store could otherwise sit in L1 indefinitely.
- `dc cvac` on a Normal WB IS virtual address reaches every cache in the domain down to PoC (D7.5.9.5).
- The DSB completes the maintenance before the `sev` (B2.6.9, D1.7.1.5).
- `g_smp_param` is cleaned and DSB-completed before the first spin store, so a waiter that sees the word sees the parameters.

**The shared line:** the spin line 0xC0–0xFF also holds `dtb_ptr32`/`kernel_entry32`. Core 0 is its only writer, and its copy was filled from DRAM after the firmware wrote it, so a write-back reverts nothing.

**The arrival flag.** On the secondary: fields, then `dsb sy`, then the `state` store. On core 0: `civac`, `dsb sy`, load `state`, then for each field `civac`, `dsb sy`, load. The DSB inside the next fetch orders the flag load before the field loads, and the writer's DSB completes the field stores (Device stores at the endpoint, cacheable stores in the coherent domain) before the flag. **This is sufficient.** `LDAR`/`STLR` alone would *not* be enough for the Device-written early lines, which need the invalidate anyway, so the DSB-plus-`civac` form is the right tool, not merely a substitute. Nobody writes write-back to an early line, so no dirty copy can exist and the B2.11 Note race cannot happen. Core 0's invalidate on the late lines is coherent maintenance, so no data is lost.

**No missing barrier or maintenance.** Each `eret` is context-synchronising, and each `msr` that matters before more EL2 work has an `isb`. Two small points remain:
- `mrs cntpct_el0` is not ordered without an `isb`, so `arr_us` and `t0` carry pipeline-scale error (m6).
- B2.11 rule 1 begins with a precondition, "all assign the same shareability attribute". The documents never address that the Device alias is treated as Outer Shareable (D7.5.9.5) while RAM is mapped Inner Shareable (C5). The technique is the right one, but its applicability is [inferred] and should be graded so.

### 5.2 The EL2 sequence — correct, with two text errors

Each write is permitted at EL2 given the observed core-0 state and the stub (hypothesis-grade):
- `SMPEN`: the stub writes `0x40` at EL3 (`:131-132`), so the expected case writes nothing. `ACTLR_EL3.CPUECTLR` = 1 would allow an EL2 write anyway (TRM note "ay").
- `CPACR_EL1` at EL2 is **verified** in the pseudocode (PDF p8586–8587). At EL1 a write traps to EL2 when `CPTR_EL2.TCPAC`=1, and to EL3 when `CPTR_EL3.TCPAC`=1. At EL2 only `CPTR_EL3.TCPAC` gates it, and the stub writes `0x33ff` (TCPAC=0). D5.2 says `TCPAC` is "architecturally UNKNOWN". That is true of S5, but S1, the authority on the implementation, gives `CPTR_EL2` a reset value of `0x33FF` (R0533 `a72_trm_r0p3_register_reset_values.txt`). State both; the EL2 write remains the more robust choice (m3).
- `HCR_EL2` written whole as `RW` is right. It also clears `IMO`/`FMO`/`AMO`; a stray one would route interrupts to EL2, where they are taken regardless of EL1's `PSTATE.I` and would be recorded as a "fault". This is an unstated reason (C7).
- Event streams: bits 2 of `CNTHCTL_EL2` (E2H = 0) and of `CNTKCTL_EL1` are correct.
- `MDCR_EL2` per core is ADR-0057 D2.5's clear, named.
- The drop to EL1 (`SCTLR_EL1` = `0x30D00800`, `SPSR` = `0x3C5`, `VBAR_EL1`/`SP_EL1` set at EL2) is consistent with `boot.S:106-114`.

**Text error (C4).** D5.3 says a failed FP proof "traps … the EL1 vector records EC `0x07`". That is true only of `FPEN`. `CPTR_EL2.TFP` traps **to EL2** ("Traps … to EL2", `ddi0487_md_cptr_el2_tfp.txt`), so the EL2 table records it: slot 8, `el=2`.

### 5.3 MMU join — correct

- The values come from core 0's live `TTBR0_EL1`/`MAIR_EL1`/`TCR_EL1`, so they cannot disagree with core 0.
- The local `tlbi vmalle1` and `ic iallu` are correct with `FB` = 0 (D7.5.9.12), and `dsb nsh` completes them (B2.6.9.1).
- `M|C|I` are set together, after `SMPEN` and before any I-cache or TLB maintenance, as the TRM requires (step 7 precedes step 17).
- Nothing rebuilds tables and nothing does set/way maintenance (R5, R8, R13).

**Walker coherence holds, but the ADR never states it.** `TCR_VALUE` has IRGN0/ORGN0 = WBWA and SH0 = Inner (`mmu.c:50-60`). The tables were written with the MMU off, straight to DRAM (`mmu.c:199-202`), and are never modified. A secondary's cacheable inner-shareable walks are therefore coherent. Add this to D4 (C11).

### 5.4 Vectors and fault policy — correct

- Both tables are 16 × 0x80 and 2 KiB aligned. I verified this on my own assembly.
- The handlers are stackless (x0–x7, x15).
- The EL1 handler routes core 0 (`cbz`) **before** computing a record index, so core 0 can never write `g_smp_rec[-1]`. The core-0 path switches to its own 4 KiB stack before the one `bl`.
- I checked the expected ESR values against the primary EC table: `0x96000005` = EC 0x25 (Data Abort, same EL), IL, DFSC level-1 translation; 0x10_0000_0000 is level-1 index 64, invalid, inside the 39-bit VA. `0x5A000000` = EC 0x16. The `HCE` = 0 case gives `0x02000000`. ELR is the instruction after `hvc`.
- **The committed excerpts do not carry all of this (BL-1).**
- Asynchronous aborts are disclosed (R-SMP-ASYNC).

**Two unstated facts:**
- The pinned stub sets `HCE`, so `el=2 vec=8` is the stub's prediction and `el=1 vec=4` would contradict ADR-0073 A2 (C6).
- "A trap to EL3 hangs, by construction" is [inferred]: `VBAR_EL3` is UNKNOWN and never written, so execution continues from an unknown vector (C10). The risk is low given `CPTR_EL3`/`ACTLR_EL3`.

### 5.5 Per-core memory — correct

- Records are 256-aligned and 512 bytes, so the early and late areas are whole lines. `g_smp_param` is one line to itself.
- The coherency granule only needs to be ≤ 256 B for areas never to share one. The A72's line is 64 B (R0534 `ccsidr`). SPEC §2.2's "not narrower than a line" points the wrong way (C5).
- `.bss` is cleared with the MMU off before any release.
- `mmu_enable` runs exactly once (`main.c:2800`; R7 checks the order).
- Canaries sit at each stack's base, separate from its top.
- Sizes check out: 48 KiB + 1.5 KiB + 64 B + 4 KiB ≈ 53 KiB.

### 5.6 Shipping and identity — correct

- OFF images are byte-identical by hash (plain and Kickstart bench).
- The fault-test refusal and the board-hash refusal are present. Both leave the R0534 probe check's R8 regexes intact.
- R-PLAIN-WERROR's `__attribute__((unused))` does not affect code generation. The build has no `-g`, so the waiver flag leaves no trace in the ELF, and the identity script would catch it otherwise.
- The board-benchmark obligation moves to the release that flips the default (D1.5, R-SMP-FLIP), following Francesco's Q1 (A).

### 5.7 Amends and verification — incomplete (BL-2, C2, C3, C9)

The Amends list misses R0460's approved specification (BL-2), stale comments (C9) and the milestone FP constraint (BL-3). Verification claims "25 rules, each with a mutant, 37 mutants", but there are 26 rules (R6b), four have no mutant, and the property that protects I3 has no rule (C2). Two object-level rules are fragile under `-O3` (C3).

### 5.8 Sitting — safe, mostly falsifiable

- Only secondaries fault. The bad load cannot reach memory (an invalid descriptor), and `hvc` with `HCE` set halts the core at EL2. Each boot is a cold start.
- P1, P3, P4 and P7 can fail. P2 and P6's benchmark part are honestly marked "recorded". **P5 cannot fail**, since "a growing count is a finding, not a fail", so call it recorded too (m5).
- Failure-table row 1 overclaims (m7).

## BLOCKING findings

**BL-1 — the ESR EC citations do not carry the decoder's or P4's claims (§6.4).**
- ADR D6.6 and SPEC §2.5 say "every name's row is quoted" in `ddi0487_md_esr_el1_ec.txt` or `ddi0487_md_esr_ec_rows.txt`. **The rows for `0b100000`/`0b100001` (`iabt-lower`/`iabt-same`) are in neither file.**
- `ddi0487_md_esr_ec_rows.txt:2` states that "the rows for 0b100000/0b100001 and 0b100100/0b100101 are in `ddi0487_md_esr_el1_ec.txt`". That file (21 lines) has only `0b100100/0b100101`, and it stops at "Data Abort exception taken". The words "without a change in Exception level", which make 0x25 mean `dabt-same`, are cut. P4 rests on that value.
- `0x07` and `0x18` are read from field text and pseudocode arguments, not from table rows.
- I confirmed the meanings on PDF p8642 (printed D24-8643): "Instruction Abort from a lower Exception level." / "Instruction Abort taken without a change in Exception level." / "Data Abort exception taken without a change in Exception level."
- **Close by:** extending the excerpt with p8642's four abort rows, correcting the header, and saying where 0x07 and 0x18 come from.

**BL-2 — an approved specification sentence is changed and not named in Amends.**
- `releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md:218-225` states the confinement rule: "asserting that the PMU's `mrs`/`msr` appear only in `am_pmu_rpi4.c` and `boot.S`". That spec already carries ratified annotations; ADR-0072 A2 annotated its sentences in place, which is the precedent.
- A-Q1 adds a third file. ADR-0074's Amends names only the script, and SPEC §2.8 says "nothing else in the script changes", which would leave the script's own header (`:2-4`) and its PASS message ("every PMU register access is in am_pmu_rpi4.c or boot.S") false.
- **Close by:** adding an Amends item that annotates R0460's spec §7 in place, and editing the guard's header and PASS message with the allow-list.

**BL-3 — overstated ratification, and an unnamed move of a milestone item.**
- ADR line 18 (and the Release Document, Q1) says Francesco's "FPU solo sui core rilasciati" "states his R0533 Q3 'sì' ('FP on every core') precisely". It does not. R0533's Q3 was "enable in R0535 on every core" (`R0533…/gate0_research.md:513-519`). Gate 0's own Q1 (A) offered "FP/SIMD is enabled on every core in ON images" (`gate0_research.md:651-654`), and Francesco narrowed it. That is his decision, and it should be recorded as a narrowing.
- The ADR then assigns core 0's FP to *SIMD Paths* (R-SMP-FP0). That is a different milestone, and the Roadmap places the item in SMP Substrate: "**the FPU and SIMD unit enabled on every core**" (`Roadmap_v2.1.md:302`). The milestone's standing constraint says the same: "the FPU/SIMD enable on every core is part of the milestone" (`SMP_SUBSTRATE_MILESTONE_STATE.md`).
- **Close by:** naming this as a deferral of a Roadmap milestone item and putting R-SMP-FP0's owner to Francesco as an explicit question (A-Q3): inside SMP Substrate (for example with R-SMP-FLIP's release), or *SIMD Paths* on his word. The Amends list must name the standing constraint either way.

## Conditions

- **C1 (§16.3):** add a structural rule that ties `SMP_SCTLR_EL1_INIT`, `SMP_SPSR_EL1H`, `SMP_SCTLR_MCI` and `SMP_STACK_SIZE` to `boot.S:106,110`, `mmu.c:64-66` and `link.ld:93`. Make the listing use the macro instead of a literal `movz`/`movk`. Narrow D4.1's "No constant is defined a second time" to MAIR/TCR/TTBR0.
- **C2:** correct the count to 26 rules (R6b is separate). R16, R20, R23 and R25 have **no mutant**, contrary to D12.1; add mutants or withdraw the claim. Add a rule and a mutant for the EL1 handler's `tbnz x7, #2` early/late selection. This is the mechanism that keeps I3, and deleting it passes every check today. R10 should also require `mrs fpcr` to come before `STEP_E 16` (G1-6).
- **C3:** R2 ("exactly one `sev`") and R3 ("`dsb sy` before the next `ldr`") are object-level rules on `-O3` C code. Loop unrolling or a register-spill `ldr` would make a correct build fail them. On target, make `smp_fetch` one `asm volatile` block (`dc civac; dsb sy; ldr`) and `smp_release_core` `noinline`, keeping the host seams separate. Gate 3 runs both rules on the real K-SMP objects; SKIP is not allowed for Gate 4.
- **C4:** fix D5.3, SPEC G1-6 and the failure table. A TFP trap goes to the EL2 table (`el=2`, `vec=8`).
- **C5:** state B2.11 rule 1's precondition and the reading that Device is treated as Outer Shareable (D7.5.9.5), graded [inferred]. Fix SPEC §2.2's granule sentence.
- **C6:** P4 should say the pinned stub predicts `el=2 vec=8` (`SCR_HCE`, `armstub8.S:60,66,123-124`). An `HCE`=0 result passes P4 but is a finding against R-SMP-STUB and ADR-0073 A2. If it happens, name an owner for proving the EL2 table on silicon.
- **C7:** D8.3's list of wake sources leaves out interrupts, and the stub enables the GIC CPU interface on cores 1–3 (`:213-236`). Cite D1.7.1.4 (p7266): a physical IRQ marked B wakes WFE only if its PSTATE mask is 0. With `IMO`=0 (step 8) and `SCR_EL3.IRQ`=0, a masked IRQ is not a wake event. Add the IMO/FMO/AMO reason to D3 step 8.
- **C8:** the Release Document outranks the specification (§11.1) but is stale. Its title says "FP/SIMD on every core", and its validation section says "12 rules", "16 mutants" and §7.3/§7.4. Revise it.
- **C9:** name the comments the design contradicts in ON images: `boot.S:5-11` ("rather than relying on the firmware's own undocumented spin-table parking") and R0123's `boot_sequence.md:20-24` ("replace this parking loop"). R8 forbids editing `boot.S`, so record them with an owner, for example R-SMP-FLIP or R-PROBE-FRAGMENT's deletion trigger.
- **C10:** regrade "a trap to EL3 hangs" (D6.7) as [inferred], since `VBAR_EL3` is UNKNOWN.
- **C11:** add walker coherence to D4. Record the coupling to `mmu.c`'s map (0xC0 is Normal WB IS; `g_level1[64]` is invalid; VA_BITS = 39) as a register row for any later edit of `mmu.c`.
- **C12:** note in Context 2 that `spin_cpu3` overlays `stub_magic`/`stub_version`, which the firmware clears (`armstub8.S:188-201`). The pre-check already covers a non-zero word.

## Minor notes

- **m1:** D3 step 7's rationale is inexact. The stub zeroes the prefetch fields itself (`0x40` written whole; R-SMP-PREFETCH: "not the reset's"). The decision stands.
- **m2:** for the configurations not hashed, OFF identity rests on edit 5 being codegen-neutral and on edits 1–4 disappearing in the preprocessor. Say so as [inferred].
- **m3:** see §5.2 (S1's `CPTR_EL2` reset value of `0x33FF`).
- **m4:** ADR D9 says "four sites"; the specification says five edits.
- **m5:** P5 cannot fail; call it recorded. Give it a prediction: in K-SMP, `wk` should be about 3/2/1 (one `eret` event plus the later `sev`s). SPEC §3.2's `wk=1/2/2` is not a prediction.
- **m6:** in the `smp_release_core` pseudocode, `seen` is unset when the loop breaks on ARRIVED. `cntpct` reads are unordered without an `isb`, which is acceptable at the 2 ms scale.
- **m7:** failure-table row 1. The stub never clears its word, so `spin` = the entry address proves core 0's clean reached DRAM, not that "nobody consumed the word". `estep=0` also fits a fault before or at the step-1 marker.
- **m8:** a fault inside `smp_core0_fatal` or the UART wait hook re-enters forever. A one-shot guard would cost two instructions.
- **m9:** probe ON plus SMP ON is "not a sitting configuration". Consider a CMake refusal, in the No Magic spirit.
- **m10:** an A72 that sets `ESR.ISV` gives `0x97…`, still EC 0x25, which is a pass.

**Recommendation to Francesco:** close BL-1 to BL-3 and C1–C12 in a Gate 1 revision, then ratify ADR-0074 (A-Q1 yes, plus the new A-Q3 on R-SMP-FP0's owner). Gate 3 stays on Opus and starts only after his ratification.

Files referenced:
- `/home/francesco/projects/Aminds/releases/R0535_Secondary_Release/docs/adr_0074.md`
- `/home/francesco/projects/Aminds/releases/R0535_Secondary_Release/specs/secondary_release.md`
- `/home/francesco/projects/Aminds/releases/R0535_Secondary_Release/R0535_Secondary_Release.md`
- `/home/francesco/projects/Aminds/releases/R0535_Secondary_Release/docs/sources/ddi0487_md_esr_ec_rows.txt`
- `/home/francesco/projects/Aminds/releases/R0535_Secondary_Release/docs/sources/ddi0487_md_esr_el1_ec.txt`
- `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md`
- `/home/francesco/projects/Aminds/tests/check_pmu_confinement.sh`
- `/home/francesco/projects/Aminds/src/hal/rpi4/boot.S`
- `/home/francesco/projects/Aminds/src/hal/rpi4/mmu.c`
- `/home/francesco/projects/Aminds/SMP_SUBSTRATE_MILESTONE_STATE.md`
- `/home/francesco/projects/Aminds/Aminds_Strategic_Roadmap_v2.1.md`
- My scratch copies: the stub at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/stub/armstub8.S`, the assembled listing in `…/scratchpad/asm/`, the DDI page text in `…/scratchpad/ddi/`
