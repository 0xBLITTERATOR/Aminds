# R0539 - R-SMP-FLIP: the SMP substrate ships (`AMINDS_SMP` on by default, core 0's FP/SIMD, the shipped-image benchmark)

**STATUS: OPENED 2026-10-10, Gate 0 DONE (`docs/gate0_research.md`), Q1-Q9 ANSWERED, Gate 1 DONE (`specs/smp_flip.md`, `docs/adr_0078.md` PROPOSED, `docs/prototype/`); Gate 2 (blind review) next.** The seventh release of *SMP Substrate* (`SMP_SUBSTRATE_MILESTONE_STATE.md`; ledger row R0539), on `main` at `2f9bf3c6` (R0538 frozen: Francesco's "Go per SMP Substrate", ADR-0077 D6). Research only: no `src/`, `include/`, `tests/`, `tools/`, `CMakeLists.txt` change; no ADR text; `reference/` untouched; nothing committed; nothing run on the board; no build run. Evidence: `docs/gate0_research.md` (cited "G0 section n"), `docs/sources/` (three new DDI 0487 M.d excerpts and `verify_quotes.sh`, 54 checks, "ALL QUOTATIONS PRESENT").

**Model in force: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy rules 10, 11, 13). **Gate 0's dependency analysis (rule 10), recorded once: no escalation; Gates 1-5 on Sonnet.** Core 0's `CPTR_EL2.TFP` / `CPACR_EL1.FPEN` write is CPU state on the shipped boot path, considered explicitly: it is a reuse of the mechanism of `smp_entry.S` steps 11-12 and 15, implemented, blind-reviewed (Opus) and observed on three cores at R0535, with core 0's `CPTR_EL3.TCPAC` observed 0; rule 11 gives Sonnet "a direct reference handler to derive the specification from". The case for the alternative (Opus for Gates 2-3 together) is in G0 section 7. A Gate 3/4 finding of the kinds listed there goes to `gate-deep-investigation` (Fable) for that finding only, with the reason recorded. No fallback was observed.

## Release definition (Manifest section 28.3)

- **Objective.** Put the secondary-core substrate of R0535 into the shipped images: `AMINDS_SMP` default ON; core 0's FP/SIMD enabled (R-SMP-FP0; ADR-0074 A-Q3 (a)); the contradicted comments reworded (R-SMP-COMMENTS); the shipped-image board benchmark Roadmap v2.1 `:302` and ADR-0077 D5 require, with its pass rule declared beforehand; the diagnostic images (board hash, probe) kept apart; what a default image prints decided against Francesco's "riduci al minimo le evidenze di boot".
- **Expected outcome.** A shipped Kickstart image that releases cores 1-3 into idle, names a core-0 fault, has `FPEN` open on core 0, prints what Francesco decides (Q3), and whose speed on the two phases where the board is below real time (*State of the Art*, *Capricorn One*) has been measured against the image before the flip under a pre-declared three-tier rule; every `-DAMINDS_SMP=OFF` image byte-identical to the R0538 base by hash; ADR-0078 ratified; the register rows R-SMP-FLIP, R-SMP-FP0, R-SMP-COMMENTS, R-SMP-DDI0487 closed.
- **Affected subsystems.** Board HAL only: `src/hal/rpi4/CMakeLists.txt` (the default, two refusal messages, comments), `boot.S` (a gated EL2 hunk and three comments), `smp_rpi4.c` (the core-0 `fpcr` proof; the compact boot line if Q3 = B), `smp_entry.S` (a comment), `tools/check_rpi4_boot_image.sh` (the FP/SIMD scan and its prose), the amended `tests/` scripts (G0 section 5.2) and their mutation runners, the run sheet. Annotation of `releases/R0123_CPU_Bare_Metal_Bring_Up/specs/boot_sequence.md:20-24`. **No** machine, model, `include/aminds/`, `mmu.c`, `mmu.h`, `link.ld`, `uart0.*`, `config.txt`, `reference/` change.
- **Excluded.** The GIC and any unmasking of interrupts (R0540, only if wanted; Q9); R0510-B's timer; reading `L2ECTLR_EL1`/`L2ACTLR_EL1` (Q8); lifting the hash/probe refusals (Q2); flipping `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER` or `AMINDS_LINE_PROFILE`; C code or FP/SIMD *use* anywhere (`-mgeneral-regs-only` stays until *SIMD Paths*); any allocation of a component to a core (*Components on Cores*); any Roadmap edit (non-normative, Francesco's); the milestone's closure.
- **Validation expectations.** Host: `verify` (Release), `check_reference_frozen.sh`, the amended structural checks and their mutants, the OFF identity by hash (plain, Kickstart, hash, probe at `-DAMINDS_SMP=OFF`), the declared diff of the ON images, the widened FP/SIMD scan, the option matrix by scratch configures, the sitting-rule script's self-test. Board: **Bare-Metal Target Validation by Francesco alone** (CLAUDE.md): the benchmark sitting, S F F S on two titles. The session stops and hands off at that step.
- **Creation criteria (section 28.3):** a validated machine behaviour changes (the shipped boot path); new acceptance tests; an architectural decision modifies existing boundaries (the default of a ratified option, one `boot.S` hunk, the output convention).

## Result of Gate 0

1. **What "flip" means.** `AMINDS_SMP` default ON for every board image; the three research options and the fault test stay OFF; the hash and probe images keep their refusal and are built with `-DAMINDS_SMP=OFF` (a configure error otherwise, not a wrong image). The refusal's stated reason ("the [SMP] lines would corrupt" the capture) is not what `tools/board_compare.sh` does with a `[SMP]` line, but lifting the refusal needs a board hash-image sitting with the substrate, which no release needs yet (G0 2.2). [read; proposal]
2. **Core 0's enable.** Seven instructions in `boot.S`'s EL2 path, after `MDCR_EL2`'s clear (`boot.S:99-101`), under `#ifdef AMINDS_SMP`; on this firmware it changes one register (`CPACR_EL1` 0 -> `0x00300000`). Same sequence as the secondaries'. An `fpcr` read at EL1 in `smp_rpi4_core0_vectors()` is the on-silicon proof. No compiler input changes; **the runtime trap that guarded stray FP/SIMD disappears, and the static scan that remains is partial**, so the release widens it. [read; inferred; proposal] (G0 3)
3. **The benchmark.** Cross-image, shipped-before against shipped-after, on the phases below real time, S F F S, a three-tier rule; there is no in-image control for the flip as a whole (ADR-0074 D1.5's "in-image on/off measurement" exists for the barrier only). [read; proposal] (G0 4)
4. **Identity and tests.** OFF images byte-identical by hash to the base; ON images differ by the declared hunk; five older scripts assert the OFF default or an unchanged `boot.S`/`CMakeLists.txt` and are amended where they live, by closed exception lists rather than moved bases. (G0 5)
5. **The asynchronous-exception tables are read:** an idle shipped core's physical IRQ/FIQ/SError is class B at EL1 (masked: DAIF is all 1) and class C at EL2; not a WFE wake event. R-SMP-DDI0487 closes; R-SMP-ASYNC needs a new owner (Q7). (G0 6)
6. **After R0539:** R0540 = the GIC only if Francesco wants it (recommended: no); the closure audit at the freeze of the last release (precedent: R0532's); his "Chiudo SMP Substrate".
7. **Both protocol families applied** (G0 section 1): the search table with dispositions, the not-read list with reasons, the source-weighting table.

## Gates

| Gate | state | model | evidence |
|---|---|---|---|
| **0** - research | **DONE 2026-10-10** (this document; Q1-Q9 to Francesco) | Sonnet | `docs/gate0_research.md`, `docs/sources/` |
| **1** - specification + ADR-0078 draft | **DONE 2026-10-10** (Sonnet; ADR-0078 PROPOSED, release-local draft revision 1; the pass rule declared in D6 and SPEC 6.4, to be ratified before the sitting) | Sonnet | `specs/smp_flip.md`, `docs/adr_0078.md`, `docs/prototype/`, `docs/sources/ddi0487_md_d1_4_4_1_eret_context_sync.txt` + `verify_quotes_gate1.sh` |
| 2 - review (blind) and ratification | **next** | Sonnet (no escalation, G0 7); the reader is blind and is told to attack the EL3-trap exposure, the partial scan, the exception lists of the amended rules, and the hash/probe decision | blind review file |
| 3 - acceptance tests and implementation | - | Sonnet | `tests/check_smp_flip.sh` and `tests/host/` (SPEC 5-6: F1-F10, the unit test, the identity script, the sitting rule), `src/`, the amended checks, the run sheet in `NEXT_BENCH_SITTING.md`; **sitting owed** |
| 4 - validation | **Francesco's sitting** (S F F S, two titles); the session stops and hands off | - (Fable only for a finding of G0 7) | `tests/target/`, `docs/gate4_board_sitting.md` |
| 5 - freeze | - | Sonnet | the ledger, the register, `CLAUDE.md` item 1, the closure audit if no R0540 follows |

## Questions for Francesco

**Q1 - What the flip covers.** `AMINDS_SMP` becomes default ON for every image of the board project; `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER`, `AMINDS_LINE_PROFILE` stay OFF-default. Yes? **Recommendation: yes.** Reason: A-Q3 (a) and your "Go per SMP Substrate" put the substrate into the shipped images; the three research options have no shipped consumer (ADR-0075 D1.4, ADR-0076 D1.4) and E-LPROF must not ship. The plain image gets the substrate too; one default is simpler than two.

**Q2 - The hash and probe images.** Keep their refusal of the substrate and build them with an explicit `-DAMINDS_SMP=OFF`; lift the refusal later, in *Components on Cores*, with a hash-image sitting that `board_compare.sh` passes? **Recommendation: yes, keep.** Reason: the hash image's job is to prove the board computes what the host computes; nothing in this release needs it with cores, *Components on Cores* will, and the proof for lifting is a board sitting of yours that today has no consumer. A forgotten flag stops at configure.

**Q3 - What a default image prints.** (A) as today: three long `[SMP]` boot lines and ` smp=3/3 wk=3/2/1`; (B) one short line on a nominal release, the three long lines only on a deviation and in the research images, the status field kept; (C) nothing on success. **Recommendation: B.** Reason: your "riduci al minimo le evidenze di boot" (2026-09-24) and the fact that your Q3 "yes" of 2026-10-09 was given while "no shipped image prints it"; B keeps the evidence that matters (a missing core is loud, `wk` is a free idle witness) and removes about 1.6 KB.

**Q4 - Core 0's FP/SIMD enable.** Seven instructions in `boot.S`'s EL2 path, **only in `AMINDS_SMP` images**, proved by an `fpcr` read at EL1 with the core-0 vectors already installed, and the boot-image scan widened to every FP/SIMD register operand (because the enable removes the runtime trap that guarded it). Yes? **Recommendation: yes, all three.** Reason: gating keeps every `-DAMINDS_SMP=OFF` image byte-identical to today's by hash (a proof that nothing else moved) and leaves R0534's probe baseline unedited; the enable is part of the substrate, and with the substrate off there are no other cores to match. The alternative, the enable in every build, widens the blast radius to the hash and probe images for no gain. The scan is a guard the release weakens, so the release strengthens it.

**Q5 - The benchmark.** *State of the Art* to `t=180s` and *Capricorn One* to `t=205s`, shipped-before against shipped-after, four boots in the order S F F S, the `pmu:` field, and the three-tier rule of G0 4.2 (tier 1: 1 point of `ratio` and 2 % of cycles per field, your R0535 thresholds; tier 2: a difference explained by `brmis` goes to you, never accepted by the session; tier 3: stop). Three titles instead of two (six boots)? **Recommendation: two titles, this rule.** Reason: these are the phases where the board is below real time, so a cost can show; a paced phase hides it. No in-image control exists for the release as a whole (G0 4.1), so a cross-image figure with the attribution is the honest form; a control image F' is built only if tier 3 is reached.

**Q6 - The ADR.** A new short **ADR-0078** (default, hash/probe, core 0's enable, output, benchmark rule; annotations to ADR-0074 D1/D5/D10, ADR-0057 D6.0, ADR-0008, ADR-0075/0076 D1.4, ADR-0077 D5) rather than an amendment A1 to ADR-0074? **Recommendation: ADR-0078.** Reason: it changes what the shipped images are (Manifest 6.3), amends five ratified clauses and has its own decisions to ratify; the permanent identifier is how ADR-0073 and ADR-0077 recorded decisions of this kind. An A1 to ADR-0074 works too and I will follow your choice.

**Q7 - R-SMP-ASYNC.** R0539 unmasks no interrupt on any core, so the row's owner ("the release that unmasks interrupts on secondaries (R0539)") has nothing to do here; the A/B tables confirm that masked interrupts are not wake events. Re-assign the row to the first release that unmasks an interrupt (R0540 if the GIC is built, else *Components on Cores*)? **Recommendation: yes.** Reason: leaving it on R0539 would close it without the thing it is about; nothing is lost.

**Q8 - R-PROBE-L2CTL.** `L2ECTLR_EL1` and `L2ACTLR_EL1` have never been read. Carry the row to *Components on Cores*' Gate 0 (the L2 under store traffic, which the tripwire measures) rather than read them in R0539 through a probe image and a sitting? **Recommendation: carry.** Reason: the flip writes no L2 control register and idle cores generate no L2 traffic of their own; a probe sitting would buy a number nobody uses until the tripwire.

**Q9 - R0540, the GIC.** Do you want the GIC (and a timer interrupt for R0510-B's vblank-aligned flip) **before** *Components on Cores*? **Recommendation: no; defer it there.** Reason: R0510-B's only consumer is the asynchronous flip, and your decision of 2026-10-02 was to wait for presentation on another core; a GIC release is new architecture (a new ADR, Opus Gates 2-3, a sitting) that also unmasks interrupts in the shipped image and reopens R-SMP-ASYNC, for a cosmetic band that stands disclosed. If you want the band gone sooner, say so and R0540 opens as the GIC; the closure audit then follows it.

## Register (proposed dispositions; G0 section 8)

R-SMP-FLIP, R-SMP-FP0, R-SMP-COMMENTS, R-SMP-DDI0487: close at the freeze (R-SMP-FLIP on tier 1, or tier 2 accepted by Francesco). R-SMP-MAPCOUPLE: stays, its weight now covers the shipped images. R-SMP-ASYNC: new owner (Q7). R-PROBE-FRAGMENT: trigger not fired; the closure audit decides. R-PROBE-L2CTL: carried (Q8). R-LAYOUT-LOTTERY: gains the tier-2 reading. All others unchanged.

## Francesco's answers (2026-10-10)

His words: *"R0539: Q1 sì, Q2 sì, Q3 B, Q4 sì, Q5 sì, Q6 ADR-0078, Q7 sì, Q8 sì, Q9 no"*.

- **Q1, yes.** `AMINDS_SMP` becomes default ON for every board image. `AMINDS_SMP_FAULT_TEST`, `AMINDS_SMP_BARRIER` and `AMINDS_LINE_PROFILE` stay OFF-default.
- **Q2, yes.** The hash and probe images keep their refusal and are built with an explicit `-DAMINDS_SMP=OFF`. The refusal is lifted later, in *Components on Cores*, with a hash-image sitting.
- **Q3 (B).** A default image prints one short line on a nominal release. The three long `[SMP]` lines appear only on a deviation and in research images. The ` smp=` status field is kept.
- **Q4, yes.** Core 0's FP/SIMD enable consists of seven `boot.S` instructions, only in `AMINDS_SMP` images. It is proved by an `fpcr` read at EL1, and the boot-image FP/SIMD scan is widened to every FP/SIMD register operand.
- **Q5, yes.** The shipped-image benchmark compares the image before the flip (S) with the image after it (F):
  - *State of the Art* to `t=180s` and *Capricorn One* to `t=205s`;
  - four boots, in the order S F F S;
  - the three-tier rule: tier 1 passes; tier 2 goes to Francesco and is never accepted by the session; tier 3 stops.
- **Q6: ADR-0078.**
- **Q7, yes.** R-SMP-ASYNC is re-owned by the first release that unmasks an interrupt, which is *Components on Cores*, since the GIC is deferred.
- **Q8, yes.** R-PROBE-L2CTL is carried to *Components on Cores*' Gate 0.
- **Q9, no.** The GIC (R0540) is deferred to *Components on Cores*. After R0539 comes the milestone's closure audit.

**Model.** Gates 1–5 run on Sonnet, as Gate 0 recommended; Francesco did not ask for Opus. Gate 0's escalation note stays on record.

**Next: Gate 1**, ADR-0078 and the specification.

## Gate 1 (2026-10-10, Sonnet): specification and ADR-0078 draft

**Written:** `specs/smp_flip.md` (the implementable form: the exact edits and listings, the output grammar G6, the widened scan with its mutants, identity by hash, the nine amended assertions, R0539's own rules F1-F10, the benchmark sitting with its three-tier rule computed from the `pmu:` field) and `docs/adr_0078.md` (**ADR-0078 "The substrate in the shipped images"**, PROPOSED: D1 the default and the image classes; D2 the hash and probe images; D3 core 0's FP/SIMD enable; D4 what a default image prints; D5 the three comments; D6 the benchmark rule; D7 verification obligations; D8 what does not change; Alternatives, Consequences, Amends / Annotates, Register, A-Q1). `docs/prototype/` holds the non-normative scratch prototype that backs the identity claims.

**What the prototype showed** (SPEC 0; all [observed] in a scratch copy of the base built with the Arm toolchain, nothing in the repository touched):

- `-DAMINDS_SMP=OFF` plain, Kickstart, board-hash and probe images are **byte-identical to the R0538 base's, image and ELF**; the default image equals the explicit `-DAMINDS_SMP=ON` one. The `boot.S` hunk assembles (28 bytes at `0x8004c`); the OFF preprocessed `boot.S` equals the base's and R0534's baseline. Per symbol the ON image differs from the same tree without the hunk in exactly `primary_core` and `hang` (the literal pool's pad).
- The compact line is 88 bytes against 1,662; R0535's host unit test passes unchanged (123 checks, golden event order intact) with one fake seam, one assertion (T15) and `-DSMP_LONG_LINES`.
- The operand scan reports 21 of 21 FP/SIMD lines of a 34-line sample where R0468's list reports 4, and trips on none of eight real images.
- **Findings against Gate 0's plan:** R10 (`msr cpacr_el1`/`msr cptr_el2` "once, in smp_entry.S") also fails; B11 also fails for `smp_entry.S` and `smp_rpi4.c`; so the amended assertions are nine, handled by one mechanism (pinned declared hunks reverse-applied by `unflip`) instead of per-rule exception lists. The hash image embeds a build identity, so its identity is shown from `git archive` extracts. A stored `core0-fp` flag was unnecessary (the line is the proof by order). **Pre-existing, not the flip's, not fixed:** `-DAMINDS_ENGINE_PROFILE=ON` (plain) does not compile at the base, `-DAMINDS_LAYOUT=pin` fails its link-time contract (both: register rows).
- After the amendments the prototype passes `check_smp_release.sh` 30/30, `check_smp_barrier.sh` 19 + 1 stated SKIP, `check_line_profile.sh` 12 + 1 stated SKIP, `check_substrate_probe.sh` 19/19, `check_pmu_confinement.sh`, R0536's unit test and the boot-image check on all eight images.

**Open for Gate 2 (the brief for the blind reader):** attack the EL3-trap exposure (D3.4, R-C0-EL3FP); the operand scan (what it still cannot see: R-FLIP-SCAN); the `unflip` mechanism (can an amended rule become vacuous? what does fuzz-0 reverse application let through?); the tier arithmetic of D6.5 (the coverage band, the favourable case, `n(H)`, the median); the reading of "a deviation" (D4.3); the hash/probe decision (D2); every citation.

**Question for Francesco:** A-Q1 (ADR-0078): ratification of D1-D8 and of the eight additions (i)-(viii) the draft makes to his answers. The sitting is not asked: it is his, after Gate 3 writes the run sheet.

