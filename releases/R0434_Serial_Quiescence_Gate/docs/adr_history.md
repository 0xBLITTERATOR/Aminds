# ADR-0043 — drafting and review history (moved out of the ratified text at Gate 5)

**Why this file exists.** Francesco's standing instruction (ADR-0040's
ratification note, §4): the ratified ADR reads as decisions,
alternatives and consequences; the attempt history lives here. Nothing
decided is only here. The full reviews are `gate2_review_attempt1.md`
and `gate2_review_attempt2.md`; the Gate 3 account is
`gate3_implementation_notes.md`; the Gate 4 report is
`../tests/host/validation_report.md`.

## Timeline (all 2026-09-04)

| step | commit | what changed |
|---|---|---|
| Gate 0 record, release document, Gate 1 draft | 3e99c02 | two-bit mask, pure, re-derived at the arc; the Gate 0 record's 42-node sweep dispositioned by matched term |
| Gate 2 attempt 1 (blind Opus) — FAIL, bounded; mechanism verified | 63788a1, 4205dec | B-1 the keyboard path does not use the RXD seam (it feeds CIA-A's SP/CNT) — the keyboard scenario and one mutation detector re-based on the seam's real clients; B-2 the ordering decision is ADR-0032 D7, and the "order between them is FREE" sentence is the code comment's; C-1 `am_chipset_serial_tx` (no `_level`); C-2 CC-28 not "C-SR"; C-3 two sweep terms matched nothing; C-4 the structural decision recorded; C-5 both reset paths; C-6 the host base; C-7 the third TX term guards a 372-clock interval, not one clock; C-8 D2 precision |
| Gate 2 attempt 2 (targeted blind Opus) — PASS WITH CONDITIONS | 35a9862 | the blockers' missed sites (the remediation had been applied from headlines, not enumerated site lists — the blast-radius failure, named); C-1 group 8 not 7; C-2 the two-machine determinism run adopted as the seam's heaviest scenario; C-3 the seam has no `src/` caller; C-4 `ser_quiet`'s zero-hit sweep criterion; C-5 the structural mechanism re-justified on R0433's check (15) as the only precedent; C-6 the helpers `|=`-only; sizeof measured unchanged |
| Ratification (Francesco) | 0f2d9b7 | "ok ratifico" |
| Gate 3 (Opus, `release/r0434-serial-quiescence-gate`) | c1225e1 (18 goldens, parent 0f2d9b7), 16772fa (the gate), 9d5df8e (mutations, G9, sweep, annotations, notes) | implemented as ratified; three EQUIVALENT mutants found (M2, M3, M11 — three predicate terms implied at the re-derivation instant), kept as redundant defence and pinned by G9's sole-falsifier counts; a comment tripped the allocation grep ("order free"); deviations D-1 (G9), D-2 (HAL untouched), D-3, D-4 (`ser_tx`'s header), D-5 (the Decision 6 → 7 citation); host proxy 3.261 → 3.154 s |
| Gate 4 | 40d83c6 (merge) | verify 28,567 / 0; host re-run 3.120 s |
| Gate 5 | (freeze commit) | this file; the clean text; the register rows |

## The pre-clean Status block and Gate 3 annotation, verbatim

- **Status:** **RATIFIED by Francesco, 2026-09-04** ("ok ratifico", on the
  summary that presented this ADR alone; recorded verbatim so the
  reading is his to correct). Gate 3 follows on a release branch,
  goldens first. History: Proposed as a Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus,
  `releases/R0434_Serial_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remediation: the mechanism D1–D3 verified correct
  at every branch and every writer; B-1 the keyboard suites do NOT use
  the RXD seam (they feed CIA-A's SP/CNT through `am_cia_serial_input`),
  so D4's keyboard scenario and the seam-clear mutation's detector were
  built on a wrong fact — replaced by seam-driven scenarios of this
  release's own; B-2 the ordering statement is ADR-0032 **D7**, not D6,
  and the sentence quoted was the CODE COMMENT's, not the ADR's;
  C-1–C-8 applied, marked "*attempt 1: Cn*"). Targeted second pass
  pending on D4/D5 and the Amends clause; **Gate 2 attempt 2** — targeted
  blind Opus, `gate2_review_attempt2.md`, **PASS WITH CONDITIONS**:
  D1–D3 untouched and re-derived (the 372-clock window, the 4/2 site
  counts, the placement, `sizeof` measured unchanged with the byte
  inserted — 8,056 / 1,319,000); B-1 and B-2 each left one or two sites
  the first remediation missed — applied from the headline, not the
  enumerated list, the failure the blast-radius rule exists for — closed
  here; C-1–C-6 applied (group 8 not 7; the two-machine determinism run
  adopted as the seam's heaviest scenario; the seam has no `src/`
  caller; `ser_quiet`'s zero-hit criterion; the structural mechanism
  re-justified on R0433's check (15) as the only precedent; the helpers
  `|=`-only), marked "*attempt 2: Cn*". **Ratifiable.** **Model, read from the settings files:** project
  `.claude/settings.json` — `permissions` only; user file — `"model":
  "opus"` (Gates 0/1 on Opus: a rule-13 deviation, recorded under rule
  14; Gate 0 escalates Gates 2 and 3 to Opus). Release document:
  `releases/R0434_Serial_Quiescence_Gate/R0434_Serial_Quiescence_Gate.md`.

- **Gate 3 annotation (2026-09-04) — the ratified Decisions above are
  NOT rewritten; this block records what implementing them found.**
  Branch `release/r0434-serial-quiescence-gate` from `main` at
  `0f2d9b7`; commits: the suite and the eighteen goldens from the
  PRE-CHANGE engine (`c1225e1`), the gate (`16772fa`), the mutations,
  the sweep, these annotations and the notes. `verify` 28,462 →
  28,567 [PASS], 0 [FAIL], exit 0 — the delta is exactly the new
  suite's 105 checks and no frozen suite moved. `sizeof(am_chipset_t)`
  8,056 and `sizeof(am_machine_t)` 1,319,000, MEASURED and unchanged,
  so `src/hal/rpi4/` stayed out of bounds and erratum 3b's trigger did
  not fire. Host proxy: 24.19 → 23.40 ns/CCK (medians of three, same
  session, against the post-R0433 base measured in that session).
  **Three findings, none of which changes a Decision:**
  **(a) D5 obligation 8 names two mutations that CANNOT be caught, and
  a third term nobody had noticed is redundant too.** "`ser_dat == 0`
  dropped" and "`ser_rx_prev == ser_rxd` dropped" both survived with
  ZERO failing checks anywhere, and no scenario could have caught
  them: at the instant each flag is re-derived those terms are IMPLIED
  by the others (after `ser_tx`, `ser_tx_cnt == 0` is reachable only
  through the rest branch, whose own guards are the other two terms;
  after `ser_rx`, every exit assigns `ser_rx_prev = level`). Gate 3
  also measured that `ser_tsr == $0001` is redundant at that site for
  the same reason. All three terms are KEPT — D1 is ratified and
  §11.1 puts it above the implementation, and §7.2's redundant-defence
  reading is ADR-0042 D1's own precedent for `den_out`. The finding is
  pinned by a new suite group (G9) that COUNTS, over 7.2 million
  post-tick instants, which terms are ever a sole falsifier: two are
  (`ser_tx_cnt == 0`, 4,760 instants — the 372-clock windows of D1's
  C-7 sharpening — and `ser_rx_cnt == 0`, 71,434), three are not. The
  redundancy is a consequence of the invalidation being COMPLETE:
  drop a term AND its site and the pair is caught at once (the M2+M5
  and M3+M6 combinations).
  **(b) A comment turned `verify` red.** The first wording of the
  helpers' comment contained "order free (see ser_tick below)", and
  `tests/check_no_dynamic_allocation.sh` greps `\b(malloc|calloc|
  realloc|free)\s*\(` over `src/` — prose included. Reworded.
  **(c) D1's "each equals its definition at every inter-tick instant"
  needs one precision.** At POST-TICK instants it is exact and the
  suite asserts it at every one of them. BETWEEN two ticks a bit may
  be 0 with its definition true, because D2 makes the SERDAT clear
  unconditional: a value-neutral write (SERDAT $0000 while the
  transmitter is already at rest) clears a bit the next tick puts
  straight back. Over-approximation in the SAFE direction, R0432's own
  shape; the unsafe direction is asserted absent at the mid-instants
  too. Scenario `serdatidle` performs it deliberately and G8 checks it.
  **Not done here, by rule:** Bare-Metal Target Validation and D5
  obligation 7's TARGET figure (RTF-3's campaign, Francesco's
  session); the live-register rows (Gate 5, per the release document's
  own Gate plan). The release is NOT frozen; the branch is not merged
  and not pushed.
