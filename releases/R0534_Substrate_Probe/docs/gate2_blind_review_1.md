# R0534 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on **Sonnet 5.5** (the Gate Model Policy default), blind, on 2026-10-08 against Gates 0–1 at `a6776405`. Recorded verbatim (the reviewer has no Write tool).

---

# Gate 2 Architecture Review — R0534 Substrate Probe

**Model in force: Sonnet** (claude-sonnet-5-5), the Gate Model Policy default, as the invoking instruction states. No fallback was observed. This is a recommendation for Francesco's approval, not a gate-pass.

## Verdict: PASS WITH CONDITIONS

The design is sound and I agree with the classification (no new architecture, no new ADR). There are no hardware-safety defects. However, the spec contradicts itself and one of Francesco's ratified terms in one place, and one planned check cannot pass on a correct build. **BL-1 to BL-3 below must be closed before Gate 3 starts.** Conditions C1–C9 are fixes to the documents and the spec.

## What I ran

- **`verify_quotes.sh`:** 104 PASS, 0 FAIL, "ALL QUOTATIONS PRESENT". The record says 99 checks, so the count is stale.
- **`verify_stub_fragments.sh`:** it needs only the pinned `armstub8.S`, which is an open fetch. I fetched it into my own scratch directory. Its sha256 is `a8b323ec…c09a`, the pin, and every fragment passed.
- **The stub itself:** I read it for the claims the record rests on. Nothing in the stub writes `HCR_EL2`, and `CPTR_EL3` is written as zero. `SCR_EL3` is `0x5B1`, which includes NS, so EL2 is Non-secure. `ACTLR_EL3` is `0x73`, which is exactly bits 0, 1, 4, 5, 6. `CPUECTLR_EL1` is written as `0x40`. `L2CTLR` gets `orr 0x22`. `SCTLR_EL2` is `0x30C50830`. `SPSR_EL3` is `0x3C9`, so the stub enters EL2h. `CNTFRQ_EL0` is 54 MHz. Only the secondaries write `GICD_CTLR`, and `setup_gic` runs on every core before the EL2 drop. These match G0 §2 and §4.
- **The `boot.S` finding:** the line citations check out.
- **An LTO experiment** (below, BL-2). I built a stand-in `substrate_probe` with the project's flags in my own scratchpad. No tree file was touched.
- **Not done:**
  - DDI 0487 was not consulted. I tried an outline lookup to reach `CPTR_EL3` and it hit a pdfminer recursion error. A page scan would be needed.
  - I did not run a host `verify`.

## 1. What is new, and the classification

Three things are new in this tree:
- C running at EL2.
- Reads of implementation-defined A72 registers whose gating is ambiguous.
- A second, conditional boot path in `boot.S` that sets its own SP and clears `.bss` before `kernel_main`.

On the other points:
- **The EL finding is correct.** `boot.S:43-44` reads `CurrentEL`. `:52-93` write `HCR_EL2`, `CNTHCTL_EL2`, `MDCR_EL2` and `SPSR_EL2`, then `eret`. `:95-96` set SP only at `at_el1`, and `:121` calls `kernel_main`. The EL2 registers are unreachable from `kernel_main`. The fragment position (after `:44`, before `:46`) is before the first EL2 write. The stub enters at EL2h, so `mov sp` loads SP_EL2. `_stack_top` is 16-aligned and above `__bss_end` (`link.ld:89-94`).
- **I agree with "Sonnet, not new architecture".** Nothing the machine depends on is written, and nothing ships.
- **I do not agree that the milestone constraint is out of play.** `SMP_SUBSTRATE_MILESTONE_STATE.md:84-86` says "a new boot path … are architecture; each is an ADR with a blind Gate 2 and Francesco's ratification before code (§6.3)". The release's defence (OFF-by-default, diagnostic) is a reading of that sentence. Reading it is Francesco's call, which is why Q2 is the right mechanism.

## 2. Priority order (§7.3) and boundaries

- **Historical fidelity:** not engaged; this is host-platform work.
- **Architectural correctness:** contained.
- **Performance:** the shipped bytes do not change.
- **Maintainability:** this is the one cost. A second copy of the `.bss` clear sits in `boot.S`, in the file R0535 will rewrite, and no row owns removing it (C3).
- **Reproducibility:** the OFF image is checked by hash.

| Boundary | Verdict |
|---|---|
| §14.2 Layer Responsibility, §14.3 No Leakage | OK. The probe sits under `src/hal/rpi4/` and includes no `aminds/` header (R1). |
| §14.4 HAL, ADR-0008 | Inside the directory boundary. No interface is created. |
| §15.6 State Ownership | `boot.S` still owns EL2 state. The probe writes only `CSSELR_EL1` (restored), SP and `.bss`. |
| §15.7 / §23.3 | Met when OFF. With the option ON the probe does perturb the boot (UART init, a second `.bss` clear, a 20 ms wait), but nothing the machine computes. |
| §16.3 No Hidden Coupling | One coupling is hidden. The probe depends on `boot.S`'s `.bss` clear being repeated, on `_stack_top`, and on the UART ring living in `.bss`. Nothing guards the duplicated loop against drift. |

## 3. The ADR question

**No new ADR is required**, on these grounds:
- **Location:** ADR-0008 covers everything under `src/hal/rpi4/`.
- **D6.0:** it governs what shipped images print, and the OFF option prints nothing.
- **D2.5 precedent:** it needed an ADR because it changed the common boot path of every image. This fragment ships in none.

That conclusion holds only if Francesco answers Q2 with an explicit yes before Gate 3. Q2 as drafted ("proceed without an ADR?") is too thin. It should say these four things:
1. This is the project's first C at EL2, with its own SP and `.bss` clear, in a build option.
2. The milestone's own standing sentence calls "a new boot path" an ADR matter.
3. If the answer is yes, the cheap honest record is a one-paragraph annotation of ADR-0008, as D2.5 did, saying diagnostic EL2 fragments under OFF options are permitted. The release does not ask for this.
4. The fragment is deleted, or stays OFF, when R0535's ADR lands (see C3).

## 4. The six checks

**Check 2 — implementation-defined reads.**
- The TRM quotations carry what is claimed. `ACTLR_EL3` bit [1] says "not accessible from a lower Exception level", which includes EL2. The `RWax`/`RWay`/`RWaj`/`RWak` notes speak only of writes. The ambiguity is real and honestly stated.
- The stub's `ACTLR_EL3 = 0x73` covers all three gates (bits 1, 0, 4), so the question is moot if the stub is the one running.
- **Containment** is the marker line, the flush, a skip token, and last position. It is adequate, with the improvements in C4.
- **R-PROBE-TRAP** has an owner (R0535 Gate 0) and a trigger.
- **"A hang costs one sitting and nothing else" is too strong.** `VBAR_EL3` resets UNK (TRM Table 4-12 per the record). The stub installs no vectors, so what an EL3 exception does is unconstrained. The record should say "accepted risk of a lost sitting; power-cycle", not "nothing else".
- **A correction to a frozen record.** R0533's `gate0_research.md:665-666` says that at EL2 "both texts agree it is readable". R0534 §4 says the opposite, which is right. It does not record that it corrects a frozen document that Francesco has read (C1).

**Check 3 — GIC.**
- **Offsets:** GICD `0x000/0x004/0x008` and GICC `0x000/0x004/0x0FC` are the GICv2 offsets. `0xFF841000/0xFF842000` follow from the S4 §6.5.1 Low Peripheral base plus S2a Table 3-1, and the stub agrees.
- **Mapping:** `0xFF841000` lies in the `mmu.c` Device block at entry 508, and the probe reads with the MMU off anyway.
- **Device attribute:** MMU-off means Device-nGnRnE. That is the Arm quotation in R0374's ground truth, so the claim is right.
- **Side effects:** none of the six reads has one. `GICC_IAR` is excluded and R4/T7 guard it.
- **Citation gap:** the quotation supports IAR only. The record lumps AIAR and HPPIR into the acknowledge hazard without a quotation (minor).
- **Expected values:** `0x466`, `0x0200143B` and `0x0202143B` decode correctly.

**Check 4 — the dump.** The comparison method is consistent with ADR-0073: the compare tool rebuilds the stub from a reader-fetched copy, and the committed build hashes are facts about builds. The storage is not consistent (BL-1).

**Check 5 — OFF identity, tests, mutants, Q1.**
- **OFF identity** holds. The preprocessed `boot.S` is token-identical (R6), the generated build files are checked (R7), and the build does not use `-g`, so a `.elf` hash is plausible.
- **Weaknesses in the harness** are BL-2.
- **Q1:** the argument is sound with the C5 qualifications.

**Check 6 — pass rule.**
- **Falsifiability:** sitting-level S1–S3 means "classified", and nearly any capture passes. That is acceptable by design, but the per-value rows are the real content, and they have gaps (C8).
- **Missing combination table:** the stub hypothesis is never explicitly marked supported, refuted or mixed from V4, V13, V15, V17 and the dump together.

## BLOCKING (close before Gate 3 starts)

**BL-1 — stub bytes, ADR-0073 S3/S5, and scope.**
- Spec §3.4 says the tool "stores no stub byte in the repository". §7 step 3 commits `tests/target/01-probe.log`, which contains sixteen `mem` lines, the 512 raw bytes. On a MATCH that log is an assembled copy of the open-source stub, against Francesco's ratified term "read and cited at a pin, never copied into the tree" (ADR-0073, item 3).
- On a NO MATCH it stores part of the closed firmware's own code, and S5 says closed binaries "each needs asking".
- Q3 asks only about decoding, after the fact. R0533's approved row (line 439 of its record) covered the words `0xd8–0xff`. Dumping the code from `0x000` to `0x1FF` is a scope expansion that was never put to Francesco as one.
- **Required:**
  - Resolve the contradiction. Either commit a redacted log (hash plus per-build difference counts, raw capture kept outside the tree like the DDI), or print a digest from the probe.
  - Add a new question (Q4) for Francesco: may the probe print, and the session store, the raw low-memory bytes? Widen Q3 from "decode" to "acquire, store, decode".

**BL-2 — R9 cannot pass on a correct build, and some checks do not do what the spec says.**
- **R9/LTO.** I built a stand-in `substrate_probe` with the project's flags (`-O3 -mcpu=cortex-a72 -flto -mgeneral-regs-only`) and a `boot.S` carrying the §2.2 fragment. `uart0_init`, `uart0_puts` and `uart0_tx_flush` are inlined into it. Its disassembly shows many non-`sp`-relative `str` instructions: MMIO writes and ring stores. R9 ("no `str`/`stp` other than sp-relative") and acceptance A6 therefore fail on a correct build. `check_pmu_confinement.sh` already records that LTO makes ELF-level checks vacuous. The probe translation unit needs `-fno-lto`, or R9 must be restated.
- **R3b.** It says the word `volatile` occurs only in `__asm__ volatile`, "so no C store or load through a pointer can exist". That is false: a plain pointer store contains no `volatile`. M3 uses a volatile store, so it never exercises the gap. Add a plain-pointer mutant, or drop the claim.
- **The `boot.S` fragment.** It is 17 lines with no host check beyond "contains `bl substrate_probe` once". M6 is the only fragment mutant. Deleting `mov sp, x0` or the `.bss` clear passes every host check and costs Francesco a sitting. Add checks for the fragment's content and mutants for dropped `mov sp`, dropped clear, and clobbered `x19`.
- **Invariant I2.** "No store to memory other than its own stack" and "read-only" are false as written. The probe calls `uart0_init()` (GPIO and UART writes) and clears `.bss`. Say what is true: it writes no system state except `CSSELR_EL1` (restored), plus the UART and GPIO state `kernel_main` re-establishes.

**BL-3 — Q2 answered by Francesco, as reposed in section 3.** No code before his answer.

## Conditions (not blocking Gate 3 start; close by Gate 3 or the freeze)

- **C1.** Add R0533's "both texts agree at EL2" to the release document's "Corrections" list, so the frozen record is annotated.
- **C2.** G0 §9 says "no PDF tool is installed". `pdfminer` 20221105 is installed, and R0533 used it on the Arm PDFs. Correct the statement.
  - Move the DDI-0487 points that were only inferred into a register row, with R0535's Gate 0 as owner and its opening as trigger. The points are: the EL2 read of `CNTPCT_EL0`/`CNTFRQ_EL0`, external-abort behaviour on a Device load, and whether `CPTR_EL3.TCPAC` also traps EL2 accesses to `CPTR_EL2`.
  - On that last point the TRM excerpt says "from EL1" only. I have a recollection that the architecture text differs. I have not checked it, and it should be read in the DDI before V6 and V8 are called Class A.
  - The CPUACTLR accessibility table is not excerpted.
- **C3.** Register gaps:
  - Add a row for the fragment's lifecycle (G0 §8: "deleted or stays OFF"), owner R0535's Gate 2, trigger R0535's opening.
  - R-PROBE-FWREV's trigger "a need" is vague. Make it any NO MATCH, or any unexpected V4/V13, because the built-in stub depends on the firmware vintage.
- **C4.** Containment:
  - Run the GIC block (B2) before CPUECTLR/CPUACTLR/L2CTLR (B1), or justify the current order. A B1 hang currently costs the GIC identity values until a rebuild.
  - `CBAR_EL1` is an `s3_1_c15` implementation-defined encoding printed inside the `cache` line, so a trap loses CLIDR and CCSIDR. Print the cache line first, or give CBAR its own marker.
  - Class A lines print only after all their reads. Add step markers, because §4's "output stops after the banner = probe-path defect" would misattribute a Class A trap.
  - "Flushed to the wire" overstates `uart0_tx_flush`, which empties the ring into the PL011 FIFO. The FIFO then drains in hardware, so detection still works. Reword it.
- **C5.** Q1:
  - The byte-identity argument holds for the same image name against HEAD, not against earlier-named benchmark images, because the name is embedded in the image. Gate 4 must state which sitting benchmarked a tree equal to HEAD's source.
  - A1 says the Kickstart-bench identity is checked "where the ROM is present". That is the benchmarked configuration, so require it. Also say that the other configurations are covered by R6/R7, not by hash.
- **C6.** V12b compare windows: the 256-byte `armstub8` build defines only `0x000–0x0FF`, so define the window per build.
  - The dump may be a NO MATCH for non-toolchain reasons (firmware-source drift from the pin). The record treats a match as likely; "expected" is the strongest grade supported.
- **C7.** Pass-rule gaps:
  - V16 has no row for a value other than `0x80000`.
  - V10's "≥ 2 MiB: the machine fits" is an overclaim.
  - V5's "no design change" is asserted without a basis.
  - Add the stub-hypothesis combination table (supported, refuted or mixed).
- **C8.** Mutant and test gaps:
  - Add a read-order mutant. T2 should compare the whole read sequence, not only marker-before-read.
  - T1's golden file is the §3.2 prediction itself, so it checks formatting only.
  - The unit test excludes the real inline-asm accessors, so only R2 and R9 check them.
- **C9.** Freeze bookkeeping: record "no new ADR" in the milestone state, per the project convention.

## Minor notes

- The release document says "nothing committed", but commit `a6776405` holds Gates 0–1.
- The "freeze at `CMakeLists.txt:260`" reference is approximate. The `add_compile_definitions` block is at lines 256–259 and the `message` line at 261.
- The sweep tool (`sweep.py`) lives in a scratchpad, so the page-return tables cannot be reproduced from the tree. This is the same as R0533.
- Spec R9's parenthesis "(three when… i.e. …)" is garbled, and it is unclear whether `CBAR` counts among the "four".
- A `CPUECTLR` prefetch-field reading is a state reading, not Q7's performance measurement. The record says "now measurable", which is accurate.

## Files

- Release document: `/home/francesco/projects/Aminds/releases/R0534_Substrate_Probe/R0534_Substrate_Probe.md`
- Research record: `/home/francesco/projects/Aminds/releases/R0534_Substrate_Probe/docs/gate0_research.md`
- Specification: `/home/francesco/projects/Aminds/releases/R0534_Substrate_Probe/specs/substrate_probe.md`
- Quotation check: `/home/francesco/projects/Aminds/releases/R0534_Substrate_Probe/docs/sources/verify_quotes.sh`
- Boot code: `/home/francesco/projects/Aminds/src/hal/rpi4/boot.S`
- Stub copy I fetched, scratch only: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/stubfetch/armstub8.S`
- LTO experiment, scratch only: `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ltosrc/` and `…/ltotest/t2.elf`
