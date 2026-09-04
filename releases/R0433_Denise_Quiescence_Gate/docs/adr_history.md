# ADR-0042 — drafting and review history (moved out of the ratified text at Gate 5)

**Why this file exists.** Francesco's standing instruction (ADR-0040's
ratification note, §4): the ratified ADR reads as decisions,
alternatives and consequences; the attempt history lives here. Nothing
decided is only here. The full reviews are `gate2_review_attempt1.md`
and `gate2_review_attempt2.md` (both the Denise owner's review); the
Gate 3 account is `gate3_implementation_notes.md`; the Gate 4 report is
`../tests/host/validation_report.md`.

## Timeline (all 2026-09-04)

| step | commit | what changed |
|---|---|---|
| Gate 0 record, release document, Gate 1 draft | a319bcc, 5f8906c | one gated clock above the loop; a cached collision constant; the BPL1DAT invalidation in the register case; sprite predicate without `spr_out` |
| Gate 2 attempt 1 (blind Opus, Denise owner) — FAIL, bounded | d5f153d | B-1 `den_load` has two callers (the fetch engine's plane-1 landing calls it directly) — the draft would have blanked every DMA-fed display; the clear moves inside `den_load`; B-2 `spr_out` added to the sprite predicate (the sixteenth shift latches the last pair as it zeroes the counter); B-3 the top-of-tick gate tripped four structural guards — the gate moved inside the per-period loop and its two helpers; C-1 insertion point; C-2 fields after `den_hist`; C-3 the two state implications; C-4 `den_out` redundant; C-5 the "no early-out" row disposed; C-6 the cache dropped for a three-operation closed form; C-7 two-commit shape; C-8 scenarios iii-b, iv fixed, iv-b; C-9 code-pattern sweep terms; C-10 the Intuition bound stated; C-11 the RTF naming row; C-12 the ratified precedent first |
| Gate 2 attempt 2 (blind Opus, Denise owner) — PASS WITH CONDITIONS | 8ac40f1 | all fifteen prior items verified closed, the in-loop shape trips none of the fourteen greps, equivalence re-derived at state level; C-1 the release document and F-DQ4 swept of the rejected shape; C-2 the purity claim false for a line-boundary flag — the playfield flag re-derived per ungated clock (exact, pure), the sprite flag at the line boundary; C-3 END of the `hpos == 0` tick; C-4 the placement contract as the real detector; C-5 the banner sentence "a scan line is not an event in Denise"; C-6 HAL untouched (seven bytes of tail padding, measured); C-7 the fifteenth structural check and the direct post-reset assertion; C-8 the register row; C-9 the expectation as a finding, counts 8 + 24; C-10 the named macros |
| Ratification (Francesco) | 689e5e2 | "i ratificate, go ahed" |
| Gate 3 (Opus, `release/r0433-denise-quiescence-gate`, cut at 026a8d8) | e0cfef8 (23 goldens), d9381e4 (the gate), 87c39ec (scenario iv-b′ and its golden, pre-change), f6f11f8 (mutations, sweep, annotations, notes) | implemented as ratified; eleven mutations caught — M3 (`spr_out` term) and M8 (top-of-tick re-derivation) survived every listed scenario and are caught only by the added (iv-b′), the sixteenth shift landing inside the boundary tick (D-5); two test-authoring bugs recorded (the CLXCON sweep first ran on the reset window); deviations D-1 (init lines; check 15 enforces three setting functions), D-2 (HAL untouched, measured three ways), D-3, D-4 (`frozen/`), D-5; host proxy 7.668 → 3.255 s |
| Gate 4 | 7b5834b (merge) | verify 28,462 / 0 re-run; host proxy re-run 3.233 s |
| Gate 5 | (freeze commit) | this file; the clean text; the register rows |

## The pre-clean Status block and Gate 3 annotation, verbatim

- **Status:** **RATIFIED by Francesco, 2026-09-04** — his reply "i
  ratificate, go ahed" to the summary that presented ADR-0041, the
  ADR-0029 D7 amendment and ADR-0042 together as the three pending
  decisions (recorded verbatim so the reading is his to correct). Gate
  3 follows on a release branch, goldens first. History: Proposed as a Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus, acting as the Denise
  owner's review,
  `releases/R0433_Denise_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remediation: B-1 the BPL1DAT invalidation was at the
  wrong site — `den_load` has TWO callers, the register case and the
  fetch engine's plane-1 landing in `bpl_tick` (ADR-0037 D6's two-site
  rule), so the draft's gate would have blanked every DMA-fed display;
  B-2 the sprite predicate missed `spr_out`, which the sixteenth shift
  leaves non-zero after the counter reaches 0; B-3 the top-of-tick gate
  tripped four structural guards (`check_denise_structure.sh` checks 6,
  8, 11, 14) and made `den_tick` a second producer of presence and
  collision bits — the gate now lives INSIDE the per-period loop and
  its helpers, which the reviewer recommended and which also covers the
  data-flowing-with-BPU-0 case; C-1–C-12 applied; the `den_hits_idle`
  cache dropped for a three-operation closed form; marked "*attempt 1:
  Bn/Cn*"; **Gate 2 attempt 2** — blind Opus, `gate2_review_attempt2.md`,
  **PASS WITH CONDITIONS**: all three blockers and twelve conditions
  verified closed, the in-loop shape trips none of the fourteen
  structural greps, the equivalence re-derived at state level; ten
  conditions applied here, marked "*attempt 2: Cn*" — the substantive
  ones: the playfield flag is now re-derived per ungated clock (eight
  operations — exact, pure, and the half that gates under Intuition)
  while the sprite flag stays on the line boundary at the END of the
  tick; the HAL files are not touched (measured: the struct has seven
  bytes of tail padding, the figure does not move); a fifteenth
  structural check is added for the two flags' single clear sites and
  reset lines (the B-1 class); the release document and F-DQ4 swept of
  the rejected shape). **Handed to Francesco for ratification.** **Model, read from the settings
  files:** project `.claude/settings.json` — `permissions` only; user
  file — `"model": "opus"` (Gates 0/1 on Opus: rule-13 deviation,
  recorded under rule 14; Gate 0 escalates Gates 2 and 3 to Opus).
  Release document:
  `releases/R0433_Denise_Quiescence_Gate/R0433_Denise_Quiescence_Gate.md`.

> **Gate 3 annotation, 2026-09-04 (implementation; the ratified text
> above and the Decisions below are NOT rewritten).** Implemented on
> `release/r0433-denise-quiescence-gate`, cut from `main` at `026a8d8`
> (R0432's Gate 5 freeze — a documentation-only descendant of the
> `86c01be` merge; `src/`, `include/` and `tests/` are byte-identical
> between them). D4's two-commit shape was followed: `e0cfef8` carries
> the suite and twenty-three goldens generated from the UNMODIFIED
> engine, `d9381e4` the gate, `87c39ec` a twenty-fourth scenario (below),
> and the goldens reproduce byte for byte. `verify` 28,462 [PASS] / 0
> [FAIL], up 138 from `main`'s 28,324, all of it this release's own
> checks. Four things Gate 4 should read as findings rather than as
> confirmations:
>
> 1. **D5's "each is set in exactly two" is enforced as THREE.**
>    `am_chipset_init` gains the two lines beside `am_chipset_reset`'s,
>    because init does not call reset and D1's own placement argument
>    (two machines in the same state carry the same flags) requires the
>    sibling site — R0432's ratified deviation D-1, applied unchanged.
>    The fifteenth structural check names all three functions. The
>    CONSTRAINT the check exists for — one clear site per flag, at the
>    right site, and a spelled reset line — is unchanged.
> 2. **D5 obligation 10's "the `spr_out` term dropped … (iv-b)" was
>    WRONG about its own witness, and mutation testing found it.** With
>    the flag re-derived at the END of the `hpos == 0` tick, that tick's
>    own q = 0 has already cleared the `spr_out` of any converter that
>    finished earlier in the line, so at the only instant the
>    re-derivation looks the term is unreachable — the mutation survived
>    all five affected suites with zero failing checks. It is reachable
>    on exactly one class of line: one whose SIXTEENTH SHIFT LANDS INSIDE
>    THE BOUNDARY TICK. Scenario **(iv-b′)** was added to produce two
>    such lines (HSTART 438, whose sixteenth shift is at q = 2 of clock
>    226, and HSTART 440, whose sixteenth shift is at q = 2 of the next
>    line's clock 0), its golden generated from the pre-change engine in
>    a worktree at `026a8d8`; the mutation is then caught by the golden
>    and by safety, and the separate mutation "re-derivation at the TOP
>    of the `hpos == 0` tick" — which every other scenario also missed —
>    is caught by liveness on the same scenario.
> 3. **The HAL is NOT touched, by measurement.** `sizeof(am_machine_t)`
>    is unchanged at 1,319,000 and `sizeof(am_chipset_t)` at 8,056 on
>    host gcc and under the `aarch64-none-elf` cross build's own
>    `_Static_assert`; `den_cur` is the last live byte at offset 8,048,
>    so the two flags land in existing tail padding. **Erratum 3b's
>    registered trigger ("the next release that touches
>    `src/hal/rpi4/`") therefore does NOT fire** — stated, not silent.
> 4. **The host figure (obligation 8), a FINDING and not a pass
>    criterion.** `timed68k` Release, same host and session, three runs
>    each, over the guest's 134,782,603 colour clocks: median **7.668 s
>    → 3.255 s**, i.e. **56.89 → 24.15 ns/CCK, a saving of 32.74 ns/CCK
>    (57.5 %)**, and 4.94× → 11.64× real Amiga speed. The `NO_DENISE`
>    attribution variant's 42.19 ns/CCK is the ceiling, so the in-loop
>    shape recovers **77.6 %** of it; the remainder is what D3's own
>    Consequences predict — four iterations, four window tests, eight
>    helper entries, twelve stores and four hold stores per gated clock.
>    The guest's 26,916,013 steps and 134,782,603 colour clocks are
>    BIT-IDENTICAL. Obligation 9's target figure remains owed to RTF-3's
>    campaign and was not attempted.
>
> D4's `tests/machine/golden/` is read as `tests/machine/frozen/`, the
> home R0432's Gate 5 froze into ADR-0041's clean text; the stale
> mention here is Gate 5's clean-text step, not a Gate 3 edit.
