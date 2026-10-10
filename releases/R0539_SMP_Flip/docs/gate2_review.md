# R0539 R-SMP-FLIP - Gate 2 Architecture Review (blind)

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`), at the invoking session's instruction, which cites Francesco's choice of Sonnet for R0539's Gates 1-5. The `gate-architecture-review` agent file's frontmatter default is Opus; it is not applied here. This is a recorded deviation from the agent's default, not a silent one. Settings read, not assumed: `/home/francesco/projects/Aminds/.claude/settings.json` carries a `permissions` block only, and `~/.claude/settings.json` has no `model`, `effortLevel` or `fallbackModel` key. The effort level in force is therefore not observable from the settings. No fallback was observed.

**Reviewed:** `releases/R0539_SMP_Flip/docs/adr_0078.md` (ADR-0078, PROPOSED, rev 1) and `releases/R0539_SMP_Flip/specs/smp_flip.md`, at `main` 98fad7aa. `src/`, `tests/`, `tools/`, `CMakeLists.txt` are identical at 2f9bf3c6 and 98fad7aa (`git diff --stat`: empty), so the ADR's base claim holds.

**What "blind" meant here.** I formed my view of every decision from the ADR, the spec, the Release Document, Gate 0, the sources, the ADRs and the code before opening the prototype's `README.md` or `identity_results.txt`. I did read the prototype's filter, its sample `.S` and the declared patches during the review, because SPEC 2.7 and 5.3-5.4 make them the normative form of the scan and the amendments. I then rebuilt and re-ran things myself rather than reading the results files; the README and `identity_results.txt` were read last, only to compare.

**What I ran** (all in `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0539-g2/`; nothing in the repository was touched; the board was not touched; no ROM/ADF/firmware bytes appear in this file):
- `docs/sources/verify_quotes.sh`: 54 checks, ALL QUOTATIONS PRESENT. `verify_quotes_gate1.sh`: 10 checks, ALL QUOTATIONS PRESENT.
- DDI 0487 M.d re-read from the PDF (sha256 matches the excerpts' header) with pdfminer: the `ERET`/`EOS` sentences (PDF p.7222), Table D1-22's NS=1/IRQ-FIQ=0/RW=1/TGE=0/IMO-FMO=0 row (B B C C) and Table D1-24's first row (B B C C), `CPTR_EL3.TCPAC` (p.8611), and `CPTR_EL3.TFP` (p.8614, not excerpted by the release; see C6).
- Independent builds (Arm toolchain 15.2.rel1, `git archive` extracts, fresh directories): base and prototype-with-`-DAMINDS_SMP=OFF` for plain, Kickstart and probe; prototype default, explicit ON, fault test, barrier, `AMINDS_NO_MUSIC`, `AMINDS_BRINGUP_STAGES`; base with `AMINDS_ENGINE_PROFILE` and with `AMINDS_LAYOUT=pin`.
- The five structural scripts, R0535's and R0536's unit tests, `check_board_hash.sh`, the other `tests/check_*.sh` that mention rpi4, and `tools/check_rpi4_boot_image.sh` on the prototype tree, plus mutations of the prototype to probe `unflip`.

---

## 1. What is genuinely new

1. **Core 0's boot path writes `CPTR_EL2.TFP` and `CPACR_EL1.FPEN`** (seven gated instructions). Mechanism already established on cores 1-3 (R0535); what is new is that it is the **shipped, single-point-of-failure core**, before any exception vector exists, with an EL3 exposure that only the board can close.
2. **The default of a ratified option flips**, so every default image carries the substrate, a new core-0 `FATAL` line, a new boot line and a new status field. This is the first release in the milestone whose code changes what `main` yields for a shipped image.
3. **A new verification mechanism**: pinned declared hunks reverse-applied by `unflip()` so that frozen release checks keep their meaning (ADR D7.2, SPEC 5.3).
4. **A pre-declared pass rule for a cross-image board benchmark**, whose outcome can stop the release (ADR D6).

Items 1 and 2 need an ADR. They also touch Manifest 6.3 (the shipped boot path and its default).

## 2. Manifest 7.3 priority order (v2.1)

- **Historical Fidelity / scanline determinism.** The machine stays on core 0; `reference/`, `src/machine/`, `include/aminds/`, the Oracle and host `verify` are untouched (`git diff --stat`, empty). The exposure is real-time speed on the two slowest phases through the layout lottery. That is what D6 exists to bound. Verdict: not traded, **but only if D6 can detect a cost** (C1).
- **Architectural Correctness.** Gating by `#ifdef AMINDS_SMP` keeps every OFF image byte-identical (I reproduced it, section 4). The enable is read-modify-write and uses `x0` only. One residue (R-C0-EL3FP) is understated (C6).
- **Performance (rank 3).** The benchmark is the right instrument in kind; its median statistic is too weak (C1). ADR D6.5 says "Historical Fidelity ranks real-time speed above convenience"; in v2.1 real-time speed is Performance, rank 3, below Fidelity and Architectural Correctness and above Maintainability and Convenience. The conclusion (a visible loss goes to Francesco) survives the correct attribution (N3).
- **Maintainability.** The `unflip` mechanism is a standing cost, disclosed (R-FLIP-DECL). It is preferable to moved bases or exception lists.
- **Reproducibility.** OFF identity by hash: reproduced. Default == explicit ON: reproduced.
- **Development Convenience** is not used as a reason anywhere. The stale CMake cache hazard is named and gated by the run sheet.

## 3. Boundaries (Manifest 14.2, 14.3, 14.4, 15.6, 16.2, 16.3; ADR-0008)

| boundary | touched? | how, and verdict |
|---|---|---|
| 14.2 Layer responsibility | no | Everything is in `src/hal/rpi4/`, `tools/`, `tests/`. No machine file. OK. |
| 14.3 No leakage | no | No Amiga behaviour enters the HAL; the HAL knows nothing new about the machine. OK. |
| 14.4 / ADR-0008 HAL boundary | yes | `boot.S` (R0123's file) gains a gated hunk in the EL2 prologue beside the `MDCR_EL2` clear of ADR-0057 D2.5. This ends ADR-0008 Amends 1's "`boot.S` has no diff" for ON images, annotated in table row 10. Consistent with ADR-0008's confinement to `src/hal/rpi4/`. No machine header. The abstract HAL interface stays deferred. OK. |
| 15.6 State ownership | yes | `CPTR_EL2`/`CPACR_EL1` are per-core state, written by the owning core's own boot path (core 0: `boot.S`; cores 1-3: `smp_entry.S`). OK. |
| 16.2 Component isolation | no | |
| 16.3 No hidden coupling | yes, disclosed | (a) `SMP_LONG_LINES` couples `smp_rpi4.c` to three option names (the file already names `AMINDS_SMP_BARRIER`). (b) Old checks now depend on a path in R0539 (`tests/host/declared/`). (c) "core0-fp=ok" is a literal whose truth depends on call order in `main.c`; that order is pinned by R7 and F4, so it is guarded, but ADR D3.3's "proof by construction of the order" should say which rules hold the order (N6). |
| 6.3 Architectural Authority | yes | Default of a ratified option, shipped output, a `boot.S` hunk, a new tool. All are put to Francesco (A-Q1 and Q1-Q9). |

## 4. Findings

Classification: **BLOCKING** = a citation that does not carry its claim, or a defect that makes Gate 2 unable to pass forward. **CONDITION** = must be fixed (in ADR/SPEC revision 2 or at Gate 3 as stated) before the stated point. **NOTE** = accuracy or hygiene, no gate effect.

**No BLOCKING findings.** I found no citation that fails to carry its claim (every `file:line` I opened carries it; every DDI/TRM statement I re-read in the PDF or the committed TRM excerpt carries it). Conditions C1 and C2 concern the pass rule and should be fixed **before A-Q1 goes to Francesco**; I would not recommend that he ratify D6 as written in revision 1.

### Citation audit (item 1)

All checked, all carry their claims, except the nits marked N3/N4:
- ADR-0074 `:46`, `:48`, `:49`, `:50`, `:109`, `:110`, `:156`, `:250`; ADR-0077 `:84`; ADR-0057 `:263-269`; ADR-0008 `:154,156`; ADR-0075 `:55`; ADR-0076 `:70`; Roadmap v2.1 `:302`; R0535 `gate4_board_sitting.md:154,234`; `CMakeLists.txt:227,232-234,241,573-575`; `check_rpi4_boot_image.sh:41,99-111`; `main.c:2691` (also reproduced: base `-DAMINDS_ENGINE_PROFILE=ON` fails on `g_kbd_model`); R0534 probe log `:70,72` (`cptr_el2=0x000033FF`, `cpacr_el1=0x00000000`). The `-DAMINDS_LAYOUT=pin` failure ("am_machine_step: matched 0 symbols") is also reproduced on the base.
- **The boot.S hunk's architectural claims:**
  - `CPTR_EL2.TFP` bit [10] is the E2H=0 layout, resets UNKNOWN, "causes execution of these instructions at EL2, EL1, and EL0 to be trapped"; trap goes to EL2 with EC 0x07 (`ddi0487_md_cptr_el2_tfp.txt`). Carries D3.1/D3.3/D3.4.
  - `CPACR_EL1.FPEN` [21:20] traps EL1/EL0 FP-register accesses (FPCR/FPSR included) to EL1 with EC 0x07 when TGE=0; resets UNKNOWN. Carries D3.3.
  - `MSR CPACR_EL1` at EL2 is gated by `CPTR_EL3.TCPAC` only; at EL1 by `CPTR_EL2.TCPAC` (`ddi0487_md_cpacr_el1_msr.txt`). Carries D3.1's "written at EL2" and D3.6.
  - `CPTR_EL3.TCPAC` covers EL2 accesses to `CPTR_EL2` and EL2/EL1 accesses to `CPACR_EL1`, reads and writes alike (`ddi0487_md_cptr_el3_tcpac.txt`, re-read at p.8611). Carries D3.4's "an untrapped read is an untrapped write".
  - **EOS/eret:** p.7222 says exactly the two sentences quoted ("If the Effective value of SCTLR_ELx.EOS is 1, the exception return is a Context synchronization event" and the EOS=0 counterpart). D3.6's "now [read]" is true for the gating; the EOS **bit position** (bit 11) is still not extracted (Gate 0 section 10 says so; the ADR does not rely on it). Fine, since the design uses an explicit `isb`.
  - Encodings: I disassembled the default Kickstart ELF: 28 bytes at 0x8004c-0x80067, `mrs x0,cptr_el2` / `and x0,x0,#0xfffffffffffffbff` / `msr cptr_el2` / `mrs x0,cpacr_el1` / `orr x0,x0,#0x300000` / `msr cpacr_el1` / `isb`, then `ldr x0` at 0x80068 and the unchanged tail to `eret`. `x19` untouched.
  - Not cited anywhere: that an `isb` makes a system-register write effective (a general architectural rule, unquoted; N7).
- **A72 TRM:** the ADR cites no A72 TRM excerpt for the hunk. The TRM does matter, see C6.

### C1 - CONDITION (before ratification): the tier-1 statistic can pass a localized regression (D6.4-D6.5, SPEC 6.4)

`adr_0078.md:103-105` and `smp_flip.md:381-391`: every statistic is a **median over H**, and tier 1 is `|dR| <= 1.0 and |dC| <= 2.0`. A cost confined to fewer than half of the H windows cannot move a median. The windows that matter most (the heavy phase) are a minority of H for *Capricorn One*.

Evidence, computed from R0537's real *Capricorn One* capture (`releases/R0537_Line_Profile/tests/target/03-k-lp-capricorn.log`, parsed with the spec's own validity rule: `30<=t<=205`, `pmu:` present, `fields>0`, `throttled=0`, H = `ratio_S<100`):
- H = {30,35,40,105,110,115,120,180,185,190,195,200,205}: 13 windows; the heavy phase (t>=180, ratio 75-90) is 6 of them.
- Identical arms: dR=0, dC=0 %.
- Synthetic F with **+8 % cycles per field and the ratio scaled accordingly in the t>=180 windows only**: n(H)=13, dR=0.00, dC=0.00 %, **tier 1 (PASS)**.
- The same +5 % applied to t>=105: dR=-4, dC=+5 %: tier 1 fails (it is the majority).

That is a vacuous pass on the very phase the benchmark was chosen to expose (ADR D6 intro: "the two slowest phases show a cost if there is one"). SPEC 6.4 records "all windows" figures as "recorded, not judged".

Required: add a second criterion that cannot be hidden by the majority. Options (any one; it is Francesco's design call, so present them in A-Q1): (a) judge each **maximal run of consecutive H windows** (a phase) with the same tier-1 test and take the worst phase; (b) judge the lower-ratio third of H by S's `ratio`; (c) also require a bound on the worst single window (for instance the 75th percentile or the maximum of `100*(cpf_F/cpf_S-1)`). Add a `--selftest` case and a mutant: "+8 % confined to the heaviest phase must not be tier 1" (the current selftest list, SPEC 6.5, has none). Re-run the tier arithmetic on R0537's captures as a sanity check.

### C2 - CONDITION (before ratification): D6.6 and SPEC 6.3/6.6 disagree about what stops the sitting, and the R-C0-EL3FP signature is incomplete

1. `adr_0078.md:108` (D6.6): "A failed V is an invalid boot, repeated; it is neither a pass nor a stop." V1 (capture complete to its stop time) and V2 (no WARNING/FATAL on an F capture) are exactly what a **hang or FATAL on an F boot** violates. `smp_flip.md:372,405` says the opposite: a hang or FATAL on an F boot is R-C0-EL3FP's finding, **stop**. The ADR wins by the spec's own precedence rule, which means a deterministic hang would be "repeated". Carve out: a hang, a `FATAL`, or a missing `core0-fp=ok` on an F boot is a stop with a finding; the repeat rule applies only to capture damage (lost bytes, interrupted run) and non-deterministic causes.
2. `adr_0078.md:102` (D6.3): `n(H) < 5` means "the sitting is *undetermined* and the numbers go to Francesco". `smp_flip.md:404`: "Undetermined or an invalid boot: repeat the boot(s) concerned". H is fixed by S alone and the machine is deterministic (the ADR says so at D6.1), so repeating gives the same H. Make SPEC 6.6 follow D6.3 for `n(H) < 5`.
3. `smp_flip.md:372`: "a hang before any [BOOT] line on boot 2 or 3 is the R-C0-EL3FP finding". That is the signature of a `TCPAC` trap at the hunk. The FP-register trap (the `CPTR_EL3.TFP` or an uncleared `CPTR_EL2.TFP` case that ADR D3.4 names) happens in `smp_rpi4_core0_vectors()`, **after** the banner and `[BOOT] 1-2` and `[BOOT] 3` have printed; its signature is a capture that ends at marker 3 with no marker 4. `adr_0078.md:68` (D3.4) says "silent hang with no UART line", which is also imprecise for that case. State both signatures in the run sheet and in R-C0-EL3FP. A silent hang between marker 3 and marker 4 is the fpcr read (an `mmu_enable` fault would be a named FATAL since the vectors are installed).

### C3 - CONDITION (Gate 3 must meet it; fix the text now): the widened scan can pass vacuously (SPEC 2.7, ADR D3.5)

`smp_flip.md:203`: the check pipes `objdump -d` through `bash "$(dirname ...)/rpi4_fpsimd_filter.sh"` and keeps the `[ -n "${FPSIMD}" ]` test. If the filter file is missing, unreadable or renamed, `bash` prints an error to stderr, `FPSIMD` is empty and the clause prints **`[PASS] no floating-point/SIMD instruction or register operand in disassembly`**. I reproduced it on the prototype: copied `check_rpi4_boot_image.sh` to a directory with no filter and ran it on the default Kickstart ELF; the output is the error line followed by that PASS. This is R0468's defect class (a guard that passes because its tool is absent), in the one clause the release is *adding* weight to, now that the runtime trap is gone. SPEC 2.7 says "the guard's three tools are not joined by a fourth"; that is the problem, not the cure.

Required: the check fails when the filter is not a readable file, and it runs the filter once on an embedded positive control (a single FP line such as `\tfadd\ts0, s1, s2` must produce output) and fails otherwise. Add a mutant (filter removed; filter replaced by `exit 0`). Alternative: keep the awk inline in the check and test the extracted text.

### C4 - CONDITION (SPEC 4.1): the filter's mutants and sample leave the numeric register range untested

The filter itself is good: I assembled a 39-line corpus of my own (crypto, `ld2`/`st4`, `tbl`, `zip1`, `ext`, `rev64`, `ushll`, `sqadd`, `fccmp`, `frintx`, `ldnp q`, `ldur q`, `mov x0,v0.d[1]`, `smov`, `ldr d0,[x0,#8]!`, `cmeq d0,d1,#0`, `addp`, `faddp`, `fmov v0.2d,#1.0`, `ld1r`, `bsl`, `mvn`, `fcvtzs`, `ucvtf`, `sxtl`, `mov v0.s[1],w0`, two `.inst` FP encodings, and `mrs/msr` of `fpsr`/`fpcr`): **37 of 37 FP/SIMD lines reported, only the two system-register accesses pass**. The old rule reports 4 of the prototype's 21 and the new one 21 of 21 (reproduced). On the default Kickstart, the default plain, the OFF Kickstart, `AMINDS_BRINGUP_STAGES`, `AMINDS_NO_MUSIC`, fault-test and barrier ELFs the filter prints nothing (149,502 instruction lines in the default Kickstart ELF).

But the sample (`fpsimd_filter_mutants.S`) has **no register numbered 10-29** (`v0`, `v1`, `v2`, `d8`, `d9`, `q31`, ...). A mutant that drops `[12][0-9]` from the register-number alternation (`stp d14, d15`, `eor v16.16b`, `ldp q20` pass) survives it. SPEC 4.1's mutant list has no numeric-range mutant. Required: add lines such as `eor v16.16b`, `stp d14, d15`, `ldp q20, q21`, `fadd s29` to the sample and mutants "drop `[12][0-9]`", "drop `3[01]`", "single digit only".

### C5 - CONDITION (before Gate 3 closes): the mutation runners cannot "run unchanged" (SPEC 5.4 last paragraph, ADR D7.5)

`smp_flip.md:312` and `adr_0078.md:118` say `mutate_smp.sh`, `mutate_smp_bar.sh`, `mutate_lprof.sh` "run unchanged" with every mutant killed. `releases/R0535_Secondary_Release/tests/host/mutate_smp.sh` `fresh()` builds its scratch tree from `src`, `include`, `third_party`, `tools`, `firmware`, three named files and its own host dir; it does not copy `releases/R0539_SMP_Flip/tests/host/declared/`. With the declared patches absent `unflip()` returns the file itself, R8 compares the hunk-bearing `boot.S` with the base, and the **unmutated copy fails**. I reproduced this on a scratch tree built the same way: `[FAIL] R8: boot.S differs from the base 3977983b`. The runner's own rule ("the unmutated copy must pass FIRST") aborts it. The same applies to the barrier and line-profile runners.

Required: amend each runner's `fresh()` to copy the declared directory (and keep the pins), state it in SPEC 5.4, and require the runner's baseline run to pass. Also state that mutants aimed at `boot.S` constants (R26 and similar) are killed by R8 first; they need a case where the *targeted* rule fails (SPEC 5.4 already asks for "a mutant per amended rule"; extend it to "killed by the rule it targets").

### C6 - CONDITION (record before ratification): R-C0-EL3FP omits the A72's own reset value for `CPTR_EL3.TFP`

`adr_0078.md:68` (D3.4) and `:186` (Register) call core 0's `CPTR_EL3.TFP` "unobserved". True, but the repository's own A72 TRM excerpt says more: `releases/R0533_SMP_Substrate_Gate0/docs/sources/a72_trm_r0p3_cptr_el3.txt`, Table 4-52, **`[10] TFP`: "1 ... trapped. This is the reset value"**, and `a72_trm_r0p3_register_reset_values.txt`, Table 4-12: `CPTR_EL3` reset **`0x00000400`** (TFP=1, TCPAC=0). So on this silicon the default is *trap to EL3*; core 0's TFP=0 depends entirely on the firmware writing `CPTR_EL3` on core 0. The chain is: firmware stub source writes `CPTR_EL3=0x33ff` at `_start` (R0535 `verify_stub_fc0e73c_r0535.sh:34`; **hypothesis-grade, S3**: it is the open stub, not necessarily the shipped one); cores 1-3 reach `fp=ok` after the same stub (observed); core 0 runs the same `_start` (inferred). Neither the ADR nor Gate 0 mentions the TRM reset value (grep: no hit in ADR-0074, R0535/R0539 Gate 0). Also, D3.4's statement "a `CPTR_EL3.TFP` trap goes to EL3" has no committed excerpt; I confirmed it in DDI 0487 M.d at PDF p.8614 ("Traps execution of instructions which access the Advanced SIMD and floating-point functionality, from all Exception levels, any Security state, and both Execution states, to EL3 ... FPCR, FPSR ...").

Required: put the TRM reset value and the chain with its grades into D3.4 and R-C0-EL3FP; add the p.8614 excerpt (and its check) to `docs/sources/`. This does not change the design or the gating; it changes the weight Francesco should give the sitting's first F boot, and it supports C2.3. (I am not citing outside knowledge about other operating systems booting this stub; that is not a project source.)

### C7 - CONDITION: A-Q1 does not list every addition to Francesco's answers (item 2)

I checked each of Q1-Q9 against D1-D8. D1 (Q1), the shape of D3 (Q4), the three-line research rule (Q3 B), the ADR itself (Q6) and the register re-owning (Q7-Q9) match his words. The eight additions the author lists are real additions and are correctly identified. **Not listed, and not "the application of his answers":**
1. **D2.2 rewrites the hash refusal's stated reason** in a ratified `FATAL_ERROR` message (`adr_0078.md:47`, `smp_flip.md:62`). Q2 said "keep their refusal". The new reason is true; the justification for dropping the old one ("`board_compare.sh` does not read `[SMP]` lines") is `[inferred]`, not run (the ADR says so, and SPEC 8 repeats it). It appears in the Amends table (row 2) but not in A-Q1. List it, or keep the ratified sentence and only append the instruction.
2. **D6.6 (V1-V6 and the "repeat" rule) and D6.7-D6.8** go beyond (iv), which covers D6.3-D6.5. With C2 they change what stops the sitting.
3. **D4.4 changes the print timing of the three research images** (all printing after the third core's wait). The ADR argues the event log is unchanged and R0535's goldens pass (I confirm: 123 checks, 0 failed, with the prototype). (iii) mentions only the compile-time rule. Say "timing", and which captures it affects.
4. **The new register rows** (R-C0-EL3FP, R-FLIP-DECL, R-FLIP-STALEDIR, R-FLIP-SCAN, R-ENGPROF-STALE, R-PIN-STALE) bind future releases; (viii) covers only the last two.
5. **The tier-1 thresholds are described as "R0535 P6's ... which he accepted as the 'no candidate effect' line"** (`adr_0078.md:105`). R0535's text (`specs/secondary_release.md:1124`) is "a median ratio difference above 1 point or a **cyc/inst** difference above 2 % is reported as a candidate effect", and "the benchmark comparison is recorded, not a pass condition". D6 applies 2 % to **cycles per field**, a different statistic, and turns a reporting line into a pass line. Gate 0's Q5 carried the same wording and Francesco answered "sì", so I do not call it a wrong answer; say it plainly in A-Q1 (iv).

### C8 - CONDITION: what `main` yields between Gate 3 and the sitting

`adr_0078.md:144` says what happens if tier 2/3 is reached ("R0539 does not freeze ... the fallback is `-DAMINDS_SMP=OFF`"). It is silent on where Gate 3's code lives until then. The log shows work lands on `main` (98fad7aa, Gate 1). In R0535-R0537 that was harmless because the default was OFF. From Gate 3 on, a plain configure of `main` yields the unvalidated ON image, which is what Francesco browses and builds (his note: keep the project dir on main). State the choice in the ADR or the run sheet: either Gate 3 stays on a branch/worktree until the tier is read, or A-Q1 records that `main` carries the ON default during the interval. This is a one-sentence decision, but it is a decision.

### Notes

- **N1 - "S F F S" rationale is wrong as written.** `adr_0078.md:100` and `smp_flip.md:372`: "each arm sits first once and last once". S sits first and last (boots 1 and 4); F sits second and third. The real property is ABBA symmetry (a linear drift cancels between arms); within each title the order is *not* balanced (SotA S then F, Capricorn F then S). Correct the sentence; the order itself is Francesco's (Q5).
- **N2 - `unflip`'s description overstates.** `smp_flip.md:296` and `adr_0078.md:115`: "any further edit outside the hunks makes the reverse application fail". `patch -R -F 0` tolerates edits elsewhere and offsets; what protects is the *downstream* comparison (R8/B12 byte equality; B11/LP5 stripped equality). I confirmed by mutation on the prototype: a stray comment line, `#0x3C5 -> #0x3C4`, and a stray `msr cptr_el2, x0` after `hang` each fail R8 (plus R26 / R10 as applicable). Behaviour is right; the sentence is not. Residual: B11/LP5 accept an added comment or blank line in `CMakeLists.txt` outside the hunks (as before the flip). `unflip` raises if `patch` is not installed (fails closed, with a Python traceback); note it.
- **N3 - citation precision.** The ADR-0074 D1.5 "closing reason" quoted in table row 4 (`adr_0078.md:156`: "a shipped-image benchmark of this change could not show anything") is at `docs/adr/0074-secondary-core-release.md:52` (the *Reason* paragraph), not `:50`. And "Historical Fidelity ranks real-time speed" (`adr_0078.md:106`, G0 4.2) mislabels 7.3: real-time speed is Performance (rank 3). The conclusion stands.
- **N4 - the sitting's headroom.** `dR` (points of an integer `ratio`) is tighter than `dC` at ratio ~80 (1 point is about 1.25 %). With the 6.3 % layout lottery (R0460) tier 1 is not the likely outcome; tier 2/3 is, and tier 3 forces F' and a Fable investigation. That is the pre-declared design and Francesco accepted tiers; the ADR could say plainly that a tier-3 can be a pure layout false alarm (the coverage band only knows `brmis`). Also, the per-window deltas include the UART time of the previous status line; S's line is 17 characters shorter (about 1.5 ms of a 5 s window, 0.03 %, below every threshold).
- **N5 - R18's silent skip.** The prototype's R18 does `continue` when the ROM is absent for the hash configures (as the original did). With four new configures the silent skip hides more. Make it a printed `[SKIP]`, consistent with F1 and "Gate 4 accepts no SKIP".
- **N6 - the "proof by order".** D3.3 is sound: `core0-fp=ok` is printed after the read; the read follows `VBAR_EL1` + `isb`; an FP trap with vectors installed is a named FATAL (EC 0x07 is in `smp_ec_name`). I confirmed the object: `msr vbar_el1; isb; mrs x0, fpcr; ret` in `smp_rpi4_core0_vectors`, and exactly one other `mrs ..., fpcr` in the image (core 1-3's, `smp_entry.S`). Two limits worth one sentence in D3.6: the order is held by R7 and F4 (say so); the compact line carries no `CPACR_EL1`/`CPTR_EL2` readback, so D3.6's "observed on core 0 ... `cpacr_el1` read back" is not delivered by a nominal capture, and Gate 0 section 7's trigger ("`cpacr_el1` on core 0 reads other than `0x00300000`") cannot fire. The proof tells "FP does not trap at EL1", which is what is needed. Not worth a readback (Smallest Correct Change).
- **N7 - small uncited or implicit points in D3.** (a) `CPTR_EL2.TFP` at bit [10] is the E2H=0 layout (the excerpt's header says so; `HCR_EL2`=0 is in the probe log); the ADR does not state the E2H=0 premise. (b) "`isb` makes the writes effective" is uncited. (c) The EOS bit position is still not extracted. None changes the design.
- **N8 - option matrix.** D1.5 does not mention `AMINDS_BRINGUP_STAGES`. I built it with the default (SMP ON) and with `AMINDS_NO_MUSIC`, the fault-test and barrier images: all build, the filter reports nothing. Add it to the "builds with the substrate" sentence if Gate 3 repeats the check.
- **N9 - scan limits (R-FLIP-SCAN).** Add that `mrs`/`msr` of `fpcr`/`fpsr` pass by design, so a stray hand-written `msr fpcr, x0` is not caught by this scan. The "literal pool decoded as code" risk is smaller than stated: objdump marks pool words `.word` via mapping symbols (the pool after `hang` is all `.word` except a `udf #0` alignment pad, which is why `hang` has one more decoded word).
- **N10 - alternatives.** The Alternatives list omits "enable `CPACR_EL1` from C at EL1, no `boot.S` change". It is not free (the TFP clear is EL2-only, and `CPTR_EL2`/`TCPAC` would be assumed from firmware), and Q4 fixed the hunk, so no change is needed; one line would make the reasoning visible.
- **N11 - ratification text in source.** SPEC 2.1-2.4 hunks say "RATIFIED by Francesco <date>". Gate 3 must put the real date and his words in; F7's "distinctive phrase" check should pin them.
- **N12 - declared patches are cut at the end of Gate 3.** They cannot be reviewed now; F3's sha256 pins and the second reader are the control. Keep the second reader.

## 5. The seven checks you asked for

1. **Citations.** Every one carries its claim (list in section 4); no BLOCKING. C6 adds a missing fact and a missing excerpt; N3 two precision nits. The boot.S hunk's claims are carried by DDI 0487 M.d (re-read) and the committed excerpts; the `isb`/context-synchronization premise is the only uncited general rule (N7).
2. **Match to Francesco's answers.** Matches; the author's eight additions are real additions and correctly labelled; C7 lists five more that should be on the list (the hash reason rewrite, D6.6-D6.8, the research images' timing, the new register rows, the metric of the thresholds).
3. **Byte identity and amendment pattern.** Reproduced: `-DAMINDS_SMP=OFF` plain `a7783780...` 609,028, Kickstart `5e1db7f3...` 891,956, probe `490ad1aa...` 615,372 equal the base's, `kernel8.img` and ELF (the hash image was not rebuilt by me; it needs the same ROM and the build identity; the author's `git archive` method is sound). Default Kickstart equals explicit ON (`72c82232...`). Per-symbol (author's `symcmp.py`, my builds): 1,325 symbols, `{primary_core, hang}` differ. Amendment pattern: amending live `tests/` scripts under a ratified ADR has precedent (R0537 on `check_component_observation.sh` and the barrier script). Amending assertions inside R0535's frozen `tests/host/` (T15 and the `-DSMP_LONG_LINES` flag) is the CLAUDE.md "amend where the assertion lives" case; acceptable once ADR-0078 is ratified, and listed as (vi). Frozen text outside tests (R0123's spec) is annotated, not rewritten. The runner gap is C5. With the prototype's amendments: `check_smp_release.sh` 30/30, `check_smp_barrier.sh` 19/19 (+1 stated SKIP, B14), `check_line_profile.sh` 12/12 (+1 stated SKIP, LP13), `check_substrate_probe.sh` 19/19, `check_pmu_confinement.sh`, `check_board_hash.sh` and 13 other rpi4-related checks pass; R0535's unit test 123/0; R0536's unit test passes. (These pass only when `SMP_GIT`/`BAR_GIT`/`LP_GIT` point at a repository holding the base commits.)
4. **The S F F S rule.** Well-defined and computable from `pmu:` and `aw: fields` (field names match `guest.c:1220-1244` and real captures). **Not vacuity-proof** (C1). Also C2 (stop/repeat), N1, N4. `n(H) >= 5` is satisfiable on both titles: from R0537's captures H is about 30 windows for *State of the Art* and 13 for *Capricorn One*; those are instrumented images, the shipped S image may shift a few windows over 100 but not enough to drop below 5.
5. **Scan widening.** Mutants: C4 (numeric range). False positives: none on eight real images (author) and on six I ran. Vacuity: C3.
6. **Core 0 failure modes.** (a) `CPTR_EL3.TCPAC`=1: `mrs x0,cptr_el2` traps at EL2, silent, **no output at all** (not even the banner); the sitting sees an empty capture while the S boot works. (b) `CPTR_EL3.TFP`=1 (the TRM reset; C6) or `CPTR_EL2.TFP` not cleared: hang **after marker 3, before marker 4**; the sitting sees it. (c) `FPEN` not effective (or entry at EL1 skipping the hunk): named `FATAL core 0 ... ec=fp-simd-trap`. (d) a late `CPACR`/`CPTR` effect missed by the `isb`: covered by the same fpcr read. All are detected by one F boot, provided the run sheet describes both silent signatures (C2.3) and D6.6 stops rather than repeats (C2.1). The sitting cannot detect an intermittent EL3 behaviour; the machine is deterministic, so this is theoretical.
7. **Smallest Correct Change / HAL / ADR-0008.** The hunk is minimal; `smp_judge` is moved out of `smp_print_arrived` unchanged because the nominal test needs the same expressions (single definition; acceptable and disclosed); printing is deferred because "nominal" needs all three cores; the new `tools/rpi4_fpsimd_filter.sh` exists to be mutation-tested (C3 is its cost); the `unflip` mechanism is the least invasive way to keep frozen checks meaningful. Two pre-existing build failures are recorded and not fixed. HAL boundary and ADR-0008: consistent.

## 6. Is a new ADR needed?

**Yes, and ADR-0078 is the right vehicle** (Q6): it reverses a ratified default, ends a ratified protection (ADR-0074 D5.4), replaces a ratified output convention (D10), and puts a pass rule on a release outcome. ADR-0078 is the next free number (`docs/adr/` ends at 0077). It contains the Manifest 7.5 parts: problem (Context), alternatives actually considered (eleven; N10 for a twelfth), chosen solution (D1-D8), consequences, future implications (Register, Consequences). It must change before ratification as in C1, C2, C6, C7, C8, and the text fixes N1-N3.

## 7. Does anything change Gate 0 or Gate 1?

- **Gate 0:** no re-scoping. The escalation decision (no Opus) stands in my reading too: the mechanism is a reuse; the one new risk is observation-only (C6). C6 raises the stakes of the first F boot; it does not make the CPU state "new" in rule 13's sense. If Francesco reads it differently, the policy alternative is Opus for Gates 2-3 together, as G0 section 7 says.
- **Gate 1 (spec):** revisions listed in C1-C8. Specifically SPEC 6.4-6.6, 2.7, 4.1, 5.4's runner sentence; ADR D3.4, D6.3-D6.6, D7.5, A-Q1, Register.

---

## Gate 2 verdict (a recommendation for Francesco's approval, not a gate-pass)

**PASS WITH CONDITIONS.**

The design is sound and its identity claims are true: I reproduced the OFF byte identity, the default == explicit ON identity, the 28-byte hunk and its encodings, the per-symbol difference, the scan's 21/21 against 4/21, the amended checks passing on the prototype, and the DDI 0487 rows the ADR relies on. No citation fails to carry its claim.

Conditions, in the order they should be met:
1. **C1** (statistic): the tier-1 rule must not pass a regression confined to the heaviest phase; **before A-Q1 goes to Francesco**. I recommend he not ratify D6 as written in revision 1.
2. **C2** (what stops the sitting; both silent-hang signatures in the run sheet): **before A-Q1**.
3. **C6** (TRM reset of `CPTR_EL3.TFP`, the chain and its grades; the p.8614 excerpt): **before ratification**.
4. **C7** (complete A-Q1) and **C8** (what `main` yields until the sitting): **in ADR revision 2**.
5. **C3, C4, C5** (non-vacuous scan with a positive control; numeric-range mutants; runners copy the declared directory and keep a passing baseline): **specification text now, tests at Gate 3**; Gate 4 does not close until they pass.
6. N1-N12: at the author's discretion; N1-N3 are text corrections that should ride with revision 2.

If Francesco prefers a stricter reading, C1 and C2 are the two items that would justify a short second blind pass of D6 only. Nothing else needs one.

Authority: I may propose and analyse. I may not approve the release past Gate 2. This is a recommendation to Francesco.
