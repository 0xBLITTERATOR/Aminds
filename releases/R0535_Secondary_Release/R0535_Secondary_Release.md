# R0535 — Secondary Release: cores 1–3 released, per-core stacks and vectors, FP/SIMD on the released cores

**Model in force for Gate 0: Opus (Opus 5.5)**; **for the Gate 1 revision 2 that rewrote this document: Sonnet (Sonnet 5.5)** — Gate 0 was a recorded rule-14 deviation from the Gate Model
Policy's Sonnet default (`docs/guides/CONCURRENT_RELEASE_PROTOCOL.md`, rules 11, 13, 14; rule 13 keeps
Gate 0 on Sonnet): R0533's Gate 0 classified R0535 as genuinely new architecture and new CPU state, and
this Gate 0 is the research that confirms it (`docs/gate0_research.md` §8.2). **OPENED 2026-10-09 at
Gate 0** (this header is Gate 0's; the state is the Gates table below), third release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`; R0533's sequence,
`releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md` §4.1). Research only: no `src/`,
`include/`, `tests/`, `tools/` change; no ADR text; `reference/` untouched; nothing committed; nothing
run on the board. Evidence: `docs/gate0_research.md` (cited §n), `docs/sources/`.

**FROZEN 2026-10-10 (Gates 0-5 complete; see the Gates table and "Result" below).** Francesco's sitting was on 2026-10-09; Gate 4 read it on Opus (Opus 5.5), as ADR-0074 assigns. **Gate 5 also ran on Opus**, the model of the session that read Gate 4, not on the table's Sonnet. This is a recorded rule-14 deviation: no model change is arranged mid-session, and the freeze is bookkeeping.

The firmware stub is cited at **`raspberrypi/tools` `fc0e73c1`** (ADR-0073 Addendum A2, `05d0aaff`,
landed during this Gate 0), hypothesis-grade until a released core is observed.

## Revision 2 — what changed in this document, per finding (C8)

Gate 2 attempt 1 (blind, Opus 5.5, PASS WITH CONDITIONS, `docs/gate2_blind_review_1.md`) found this document stale: it outranks the specification (Manifest §11.1) and still carried Gate 0's design. Each finding below is applied to **this** document; the ADR (`docs/adr_0074.md`) and the specification (`specs/secondary_release.md`) have their own tables.

| finding | what changed here |
|---|---|
| **C8** | the title ("FP/SIMD on every core" → "on the released cores"); the Release definition (objective, expected outcome, affected subsystems, validation expectations: "12 rules", "16 mutants" and "§7.3/§7.4" are replaced by the specification's 29 rules, 53 mutants and §6); the Gates table; a Gate 0 section note; the Gate 1 section |
| **BL-3** | Francesco's Q1 answer is recorded as a **narrowing** (his decision) of R0533 Q3 and of Gate 0's Q1 (A) offer, not as "a precise restatement"; core 0's FP is deferred; A-Q3 is open |
| **BL-2** | the Amends list (ADR) now covers R0460's `pmu_instrument.md` §7; the guard's header and PASS message change with its allow-list |
| **BL-1, C1–C7, C9–C12, m1–m10** | in the ADR and the specification; summarised in "Gate 1, revision 2" below |

## Release definition (Manifest §28.3)

- **Objective:** release cores 1–3 from the firmware's spin table into project code; give each its own
  stack, EL2 and EL1 exception vectors with fault policy (a) (R0533 Q6), its own EL2 configuration,
  the coherency join on core 0's translation tables, and FP/SIMD enabled **on the released cores only**
  (Francesco's Q1 answer, a narrowing of R0533 Q3; core 0's share is deferred, ADR-0074 A-Q3; the flag kept);
  leave each in an idle `wfe` loop doing no machine work; report every core's state through per-core
  records that core 0 prints.
- **Expected outcome:** ADR-0074 ratified; an implementation behind an OFF-default option (if Q1 is
  answered (A)); a board sitting that confirms the park-and-release protocol on silicon (ADR-0073's
  register row) and observes cores 1–3's state for the first time, plus a recorded fault test.
- **Affected subsystems (as revised at Gate 1, revision 2):** the board layer only: new `src/hal/rpi4/smp_layout.h`, `smp_rpi4.h`, `smp_rpi4.c`, `smp_entry.S` (no `aminds/` header); `main.c` (**five small edits**: the include, one call before `mmu_enable`, one call after marker 4, the status-line field, R-PLAIN-WERROR's attribute); the board `CMakeLists.txt` (two options, three refusals); the root `CMakeLists.txt` (registrations); `tests/check_pmu_confinement.sh` (allow-list, header and PASS message, A-Q1); `tools/check_rpi4_driver_syntax.sh` (three passes); `tools/check_rpi4_boot_image.sh` (comment only). **No diff in `boot.S`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`** (Gate 0 had listed `boot.S` and `mmu.h`). Nothing the machine computes.
- **Excluded:** any machine work on a secondary; the GIC and any interrupt unmasking (R0539, after a
  go); the barrier and its measurement (R0536); the line profile (R0537); the prefetch fields (Q7,
  "misurare prima"); lifting `-mgeneral-regs-only` (*SIMD Paths*); any change to `reference/`.
- **Machine configuration baseline:** unchanged (Amiga 500 OCS PAL).
- **Validation expectations (as revised; the normative text is the specification, §5-§7):** a structural check, `tests/check_smp_release.sh`, of **29 rules** (R1-R25, R6b, R26-R28) with **53 mutants**, each rule having at least one, the object-level rules run on the real K-SMP objects at Gate 3 and never SKIPped at Gate 4; host unit tests T1-T18 of the release/poll/report logic through seams; the OFF identity of the shipped images by hash (plain and Kickstart bench); the existing boot-image check on OFF, K-SMP and K-SMP-FAULT images; `verify`; `check_reference_frozen.sh`; the Oracle not rerun (nothing the machine computes changes); the board sitting of SPEC §6 (three cold boots) with the pass rule P1-P7 of SPEC §6.5. (Gate 0's record, §7.3 and §7.4, had this as 12 rules, 16 mutants and a sitting of its own; the specification supersedes it.)

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** — research | **DONE 2026-10-09** (awaiting Francesco's answers Q1–Q6) | Opus (deviation, recorded above) | `docs/gate0_research.md`; `docs/sources/` (`verify_quotes.sh`: 98 checks, ALL QUOTATIONS PRESENT; `verify_stub_fc0e73c_r0535.sh`: R0535 STUB FRAGMENTS VERIFIED on a copy fetched at `fc0e73c1`) |
| 1 — specification + ADR-0074 draft | **DONE 2026-10-09, revision 2** (revision 1 was Gate 2 attempt 1's input; revision 2 applies its findings; ADR-0074 was a release-local draft, now **RATIFIED**, see Gate 2) | Sonnet (rule 13) | `specs/secondary_release.md` (revision 2); `docs/adr_0074.md` (revision 2); `docs/sources/` (`verify_quotes.sh`: 157 checks, ALL QUOTATIONS PRESENT; `verify_stub_fc0e73c_r0535.sh`: R0535 STUB FRAGMENTS VERIFIED on a copy at the pin) |
| 2 — architecture review (blind) | **ACCEPTED 2026-10-09; ADR-0074 RATIFIED by Francesco** ("atifico ADR-0074, A-Q3 a", first letter lost in transmission; revision 2; A-Q3 (a)). Attempt 1: PASS WITH CONDITIONS (BL-1, BL-2, BL-3; C1-C12; m1-m10), applied as revision 2; no attempt 2 was asked for | **Opus** (rule 13) | `docs/gate2_blind_review_1.md`; `docs/adr_history.md`; `docs/adr/0074-secondary-core-release.md` |
| 3 — implementation | **DONE 2026-10-09** (`8c86cdce`, notes `39e9bf96`; guard finding resolved by Francesco, "guardia: a", `40fd7e49`): OFF builds byte-identical to the base; R-PLAIN-WERROR resolved; structural check 30 rules / 0 failed; 54/54 mutants killed; unit tests T1-T18 pass; `verify` 31,272/0; boot check 40/0 on K-OFF, K-SMP, K-SMP-FAULT | **Opus** (rule 13) | `docs/gate3_implementation_notes.md` |
| 4 — validation (Francesco's sitting) | **DONE 2026-10-10** (sitting 2026-10-09; `040ce09f`). Grammar PASS on the three originals; **P1-P7 hold**; `HCE` = 1 observed (core 3: `el=2 vec=8`); arrival 5-6 µs; no P6 effect; object rules re-run on both ON builds (30/0, no SKIP); A1-A8 met | **Opus** (rule 13); no Fable call needed | `docs/gate4_board_sitting.md`; `tests/target/01-k-off.log`, `02-k-smp.log`, `03-k-smp-fault.log` |
| 5 — freeze | **FROZEN 2026-10-10**: ADR-0073's row annotated closed; register rows and ledger updated in `SMP_SUBSTRATE_MILESTONE_STATE.md` (A7); `NEXT_BENCH_SITTING.md` marks the sitting done | Opus (recorded deviation from Sonnet, above) | this document; `docs/adr/0073-smp-substrate-sources.md`; the milestone file |

## Gate 2 and the ratification (2026-10-09)

ADR-0074 revision 2 (`c9b18b51`) was **RATIFIED by Francesco 2026-10-09**: "atifico ADR-0074, A-Q3 a" (the first letter "r" of "ratifico" lost in transmission; recorded as received). He answered **A-Q3 (a)**: core 0's FP/SIMD enable stays inside *SMP Substrate*, owned by the release that flips `AMINDS_SMP` on by default (R-SMP-FLIP); no Roadmap item moves. A-Q1 was answered earlier ("sì, aggiungi smp_entry.S alla whitelist"). The ratified ADR is `docs/adr/0074-secondary-core-release.md`; the history is `docs/adr_history.md`; the annotations to ADR-0008 (two, closing R-0008-D25), ADR-0057 D2.5 and D6.0, ADR-0073's register row, R0460's `pmu_instrument.md` §7 and the milestone file's standing constraint were applied in the ratification commit; Roadmap `:302` is named, not edited. **Gate 3 is next, on Opus; no code is written yet.** *(Superseded: Gates 3-5 are done; see the Gates table and "Result" below.)*

## Result of Gate 0 (one line each; grades in the record)

*Gate 0's results, kept as recorded. Items 2 (FP/SIMD on every core; `CPACR_EL1` written at EL1; C after the join), 5 (12 rules, 16 mutants) are superseded, and item 6's Amends list is extended (ADR Amends 7-9), where the specification's section 0 and revision 2 say so; this document's Gate 1 sections below are current.*

1. **Release** (§3): per core, sequentially: pre-check the word is 0, store the entry address at
   `0xD8 + 8·n`, `dc cvac`, `dsb sy`, `sev`, wait ≤ 10 ms for a store-release arrival flag. The clean is
   required because the waiter reads with its MMU off (Device-nGnRnE) and core 0 writes Write-Back
   (DDI 0487 B2.11, D8.2.12.1, D7.5.9.5, B2.6.9, D1.7.1.5 [read]); the waiter's side is [hypothesis: S3,
   `fc0e73c1`], checked by the sitting; a wrong hypothesis is a reported non-arrival with a step marker,
   never a hang of core 0.
2. **Secondary entry** (§4): assembly until the MMU join (Device accesses, B2.8.2 [read]); `VBAR_EL2`
   first; record the EL2 state; SMPEN written only if clear (OR, never `0x40`); `HCR_EL2` written whole
   (`RW`); EVNTEN cleared; `MDCR_EL2` per core; `CPTR_EL2.TFP` cleared; drop to EL1 like core 0;
   `VBAR_EL1`; FPEN `0b11` with an `mrs fpcr` proof; join core 0's tables (no rebuild, no set/way, local
   TLBI/IC); 16 KiB `.bss` stacks; early/late record lines with one writer each; idle `wfe` loop with a
   wake counter.
3. **Core 0's side** (§5): secondaries never print, never touch PMU globals, never clear `.bss`; release
   only after `mmu_enable`, which must never run again (DDI 0487 D7.5.9.16.1 [read]); idle secondaries'
   L2 footprint a few KiB [inferred]; the status-line WARNING fires R-PLAIN-WERROR.
4. **Probe fragment** (§6): keep OFF, unchanged (the instrument for a firmware change) — Q5.
5. **Verification** (§7): host structural check, unit tests, 16 mutants; a three-boot sitting (K-OFF,
   K-SMP, K-SMP-FAULT); P1 = every secondary arrives at EL2 and joins (confirms the stub on silicon);
   the cost of idle cores is recorded with the `pmu:` field and a wake counter, bounded across images,
   measured in-image by R0536.
6. **ADR-0074** (§8.1), amending/annotating ADR-0008 (+ R-0008-D25's missing D2.5 note), ADR-0057 D2.5
   and D6.0; **model**: Gate 1 Sonnet, Gates 2–4 Opus, Gate 5 Sonnet (§8.2).

## Questions for Francesco (verbatim in `docs/gate0_research.md` §9)

Q1 ship behind an OFF option until the go/no-go (rec. (A)) · Q2 vectors on core 0 too (rec. yes, in ON
images) · Q3 what ON images print (rec. `[SMP]` boot lines + a short status field + Q6's WARNING) · Q4 a
deliberate fault test in the sitting (rec. yes) · Q5 the probe fragment (rec. keep OFF) · Q6 SMPEN set by
OR only if clear (rec. yes).

## Hands (Francesco alone)

The sitting of SPEC §6 after Gates 1–3 (three boots, about 15 minutes); before it, confirm the card's firmware
is unchanged.

## Register (record §10)

R-SMP-DDI0487 answered for R0535's rules (open for R0536's ordering); R-SMP-STUB and ADR-0073's
"Park-and-release protocol confirmed on silicon" close at Gate 4 if P1 holds; R-PROBE-TRAP (writes) and
R-PROBE-TCPAC (cores 1–3) close at Gate 4; R-PROBE-ABORT closed as a design input; R-PROBE-FRAGMENT
decided at Gate 2; R-0008-D25 and R-PLAIN-WERROR handled by this release; proposed new rows
R-SMP-ASYNC and R-SMP-STACKSIZE.

## Francesco's answers (2026-10-09)

His words: *"R0535: Q1 A (solo kernel speciali, FPU solo sui core rilasciati), Q2 sì, Q3 sì,4 sì, Q5 tieni, Q6 sì"*.

- **Q1 (A).** An OFF-default option, `AMINDS_SMP`, in special kernels only; shipped images stay byte-identical. **FP/SIMD is enabled only on the released cores.** This is a **narrowing, his decision**, of his R0533 Q3 "sì" ("enable in R0535 on every core", `releases/R0533_SMP_Substrate_Gate0/docs/gate0_research.md:513-519`) and of Gate 0's own Q1 (A) offer ("FP/SIMD is enabled on every core in ON images", `docs/gate0_research.md:651-654`): both included core 0. (Revision 1 of this document and of the ADR called it "a precise restatement"; the Gate 2 review corrected that, BL-3.) It defers core 0's FP and with it the Roadmap's "FPU and SIMD unit enabled on every core" (`Aminds_Strategic_Roadmap_v2.1.md:302`) and the milestone's standing constraint (`SMP_SUBSTRATE_MILESTONE_STATE.md:91-92`): ADR-0074 **A-Q3** asks where it goes.
- **Q2, yes.** Core 0 gets exception vectors too, in ON images: one `FATAL` line (ESR, ELR, FAR), then the board halts.
- **Q3, yes.** ON images print:
  - one `[SMP]` line per core at boot;
  - ` smp=3/3 wk=a/b/c` on every Kickstart status line;
  - after a secondary's fault, ` WARNING smp: core n fault … benchmark=void` on every line.
- **Q4, yes.** The sitting includes the deliberate-fault image (core 2: a bad memory access; core 3: `hvc`; core 1 idle).
- **Q5, keep.** The R0534 probe fragment stays OFF and unchanged (R-PROBE-FRAGMENT).
- **Q6, yes.** On cores 1–3, SMPEN is set only if it is clear, by that one bit; the prefetch fields are left as found.

**Next: Gate 1** (done: see "Gate 1" below).

## Gate 1 (2026-10-09, Sonnet): the specification and ADR-0074 (proposed)

Written: `docs/adr_0074.md` (**ADR-0074 "Secondary-core release and the per-core substrate on the Pi 4", PROPOSED**, D1-D12, with an Amends/Annotates list, a Register and two questions; Francesco's answers of 2026-10-09 are its recorded basis, **not** a ratification) and `specs/secondary_release.md` (revision 1: the code change with the normative `smp_entry.S` and `smp_layout.h` listings, the output grammar, the failure table, the host validation - 25 structural rules [26 in fact: R6b], 18 unit tests, 37 mutants [revision 1's figures; revision 2: 29 rules, 53 mutants] - and the board sitting with the pass rule P1-P7). New excerpts in `docs/sources/` (`ddi0487_md_cpacr_el1_msr.txt`, `ddi0487_md_esr_ec_rows.txt`); `verify_quotes.sh` now has 127 checks. The assembly listing was assembled and disassembled with the cross toolchain for this Gate (scratch only, nothing in the tree).

**Revisions to this document's Gate 0 definition** (SPEC section 0 has the table and the reasons):

- **`boot.S` and `mmu.h` have no diff, and neither do `mmu.c`, `link.ld`, `uart0.*`.** Core 0's FP is not enabled (Q1: "FPU solo sui core rilasciati"); the secondaries take `TTBR0/MAIR/TCR` from core 0's live registers through a parameter line instead of a shared header.
- `CPACR_EL1.FPEN` is written on the secondary **at EL2**, not at EL1 (an EL1 write is gated by the unobserved `CPTR_EL2.TCPAC`).
- The secondary path is **assembly from entry to idle**; no C runs on a secondary in this release.
- New: a stack proof and a per-core wake counter (the `stk=` and `wk=` fields), and one **finding**: `tests/check_pmu_confinement.sh` fails on `smp_entry.S` (it names `MDCR_EL2`); its allow-list gains the file (ADR-0074 A-Q1).
- Affected subsystems, as revised: new `src/hal/rpi4/smp_layout.h`, `smp_rpi4.h/.c`, `smp_entry.S`; `main.c` (five small edits, one of them R-PLAIN-WERROR's attribute); the board `CMakeLists.txt`; the root `CMakeLists.txt` (registrations); `tests/check_pmu_confinement.sh` (one word); `tools/check_rpi4_driver_syntax.sh` (three passes); `tools/check_rpi4_boot_image.sh` (comment only).

**Open for Francesco** (revision 1's list, superseded by "Gate 1, revision 2" below): A-Q1 (answered), A-Q2, and A-Q3. **Gate 3 does not start before the ratification.**

**Hands (Francesco alone), unchanged in kind:** the three-boot sitting of SPEC section 6 after Gates 1-3, about 15 minutes; before it, confirm the card's firmware is unchanged (`start4.elf` 2026-06-18, no `armstub*.bin`).

## Gate 1, revision 2 (2026-10-09, Sonnet): Gate 2 attempt 1's findings applied

Input: `docs/gate2_blind_review_1.md`. Written: `docs/adr_0074.md` and `specs/secondary_release.md` (**revision 2**, each with a "Revision 2 - what changed, per finding" table at the top), this document, and the excerpts: `docs/sources/ddi0487_md_esr_ec_rows.txt` (the four abort rows complete, p8642; the `0x07` and `0x18` table rows, p8640 and p8641; the header corrected), `ddi0487_md_d1_7_event_register_sev.txt` (D1.7.1.4's interrupt bullet, p7266), `verify_quotes.sh` (**157 checks**) and `verify_stub_fc0e73c_r0535.sh` (four more stub fragments). The listing of SPEC section 2.4 was assembled again in a scratch directory outside the tree: 1,068 bytes of `.text.smp` (1,136 with the fault test) and two 2 KiB vector tables, no FP/SIMD hit. No `src/`, `include/`, `tests/`, `tools/`, ADR-file, Manifest or Roadmap edit; `reference/` untouched; nothing committed; nothing run on the board.

Substantive changes beyond text: three new structural rules (R26 the four copied constants tied to their sources; R27 the EL1 handler's early/late selection; R28 a one-shot guard in `smp_core0_fault`) and 16 new mutants; `smp_fetch` one `asm volatile` block on target and `smp_release_core` `noinline`; the listing uses the macros; CMake refuses SMP with the probe; the guard script's header and PASS message change with its allow-list; Amends items 7-9.

**Open for Francesco (ADR-0074, "Questions"):** **A-Q2** the ratification, after the Gate 2 owner has read revision 2; **A-Q3** where core 0's FP/SIMD enable goes - (a) inside SMP Substrate, with the release that flips `AMINDS_SMP` on by default (recommended), or (b) *SIMD Paths*, on his word. A-Q1 is answered (below). **Gate 3 does not start before the ratification.**

## Francesco's answer to ADR-0074's A-Q1 (2026-10-09)

His words: *"A-Q1: sì, aggiungi smp_entry.S alla whitelist"*.

`src/hal/rpi4/smp_entry.S` is added to `tests/check_pmu_confinement.sh`'s `ALLOWED` list. That file names `MDCR_EL2` because each released core mirrors core 0's `MDCR_EL2` clear (ADR-0057 D2.5). The change is applied at Gate 3, when the file exists, **together with the guard's header (`:2-4`) and PASS message (`:30`)**, which the allow-list alone would leave false (BL-2; SPEC §2.8, R24), and with the annotation of R0460's `pmu_instrument.md` §7 in the ratification commit (ADR Amends 7). This answer covers A-Q1 only. It was given while blind Gate 2 attempt 1 was running, and ADR-0074 as a whole is still PROPOSED (A-Q2).

## Result (Gate 4, 2026-10-10; `docs/gate4_board_sitting.md`)

Francesco ran the three cold boots on 2026-10-09 and reported *"Test completed, no flickers on screen, logs in the directory"*. Each capture passed `check_log_grammar.sh` on the original and is committed under `tests/target/`.

- **P1 holds. The park-and-release protocol is confirmed on silicon.** Cores 1, 2 and 3 each arrived at EL2 from the firmware's spin table (`0xD8 + 8n`). Each line reads `midr` r0p3, `hyp=ABC`, `fp=ok`, `join=ok` (core 0's `TTBR0`, `SCTLR_EL1` = `0x30D01805`), `stk=ok` (each core's own 16 KiB top) and `fault=none`.
- **P2 is recorded.** Every value is the same on the three cores, and every value core 0 showed at R0534 recurs (grade A). `smpen=found`: `CPUECTLR_EL1` = `0x40` on all four cores. `mdcr_el2` = `0x6` is the TRM reset value (B). `cnthctl` = `0x3` is architecturally UNKNOWN on reset and harmless (C).
- **P3 holds.** No stray fault or WARNING in boots 1 and 2.
- **P4 holds, and the EL2 table works on silicon.**
  - Core 2: `esr=0x96000005` (EC `0x25`, translation fault level 1), `far=0x0000001000000000`, `el=1 vec=4`.
  - Core 3: `esr=0x5A000000` (EC `0x16`, `hvc`), `el=2 vec=8`. This is the stub's `SCR_EL3.HCE` = 1, as predicted.
  - Both WARNINGs are on all 37 status lines, and core 0 ran to the end.
- **P5:** `wk=3/2/1` constant, exactly as predicted, with no spurious wake in 185 s. The fault image's `1/0/0` follows from the listing.
- **P6 holds.** The benchmark is recorded. `ratio` is 100 in every window of every boot. `cyc/inst` is −0.12 % against K-OFF, with `brmis` −4.4 %: the layout lottery's signature, and no candidate effect. Two halted cores and three idle ones look the same to core 0. R0536 measures inside one image.
- **P7 holds.**
- **§6.7: arrival 5-6 µs on every core**, against R-SMP-TIMEOUT's 2,000 µs. The 10 ms timeout has a margin of about 1,600×.
- **Register (A7):**
  - **CLOSED:** ADR-0073's "Park-and-release protocol confirmed on silicon", R-SMP-STUB, R-PROBE-TRAP (writes) and R-PROBE-TCPAC (cores 1-3; `TCPAC` = 0 on all four cores).
  - **Closed unopened:** R-SMP-EL2TABLE.
  - **Closed as measured:** R-SMP-TIMEOUT, trigger retained.
  - **Updated:** R-SMP-PREFETCH, which takes R-PROBE-TRAP's residue: no EL2 write to an IMPLEMENTATION DEFINED register has been observed, because step 7 was skipped with SMPEN found set. R-SMP-COMMENTS gains a third comment (`smp_entry.S:214-215`, F3).
  - The other ADR-0074 rows stand as ratified.
- **A1:** boot 1's image *is* the base's (`3977983b`, `71b3df4e…`). It is the benchmark of a tree equal to the base's source.
- **Findings** (`docs/gate4_board_sitting.md` §11): F1 `cnthctl`; F2 `mdcr_el2`; F3 the `smp_entry.S` comment; F4 five of `verify_quotes.sh`'s base-text checks fail at HEAD by Gate 3's specified edits (present at `3977983b`); F5 the captures were taken with picocom, not `cat | tee`.

**Next in the milestone: R0536 Barrier Instrument** (R0533's sequence), starting from idle secondaries that are now an observation.
