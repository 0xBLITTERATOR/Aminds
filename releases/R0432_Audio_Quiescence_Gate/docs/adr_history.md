# ADR-0041 — drafting and review history (moved out of the ratified text at Gate 5)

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
| Gate 0 record, release document, Gate 1 draft | 04d94a7 | D1 predicate `state == IDLE && !aud_on`; per-CCK re-derivation "at the end of every arc"; F-AQ3 quoting node0013 from memory |
| Gate 2 attempt 1 (blind Opus) — FAIL, bounded | 67d972b, 71b410c | B-1 the equivalence proof false: the exit arcs into 000 leave `aud_percnt` stale (011→000 at perfin → `aud_percnt == 1`), and R0413's frozen assertion checks the reload — the predicate gains `aud_percnt == aud_per`; B-2 the node0013 quotation was not in the corpus — re-sourced from node0013's real text and node00F2; C-1 the attach delivery named with its three dependencies (write-path routing, x+1 direction, ascending loop order); C-2 the DMACON site is the SET/CLR tail; C-3 re-derivation as one line in `aud_tick` after each `aud_arc`; C-4 three sizeof sites, the `fifty-seven` sweep term; C-5 the R0396 trace is blind to audio DMA — re-labelled non-interference, `dma_slot_taken` added to the golden; C-6 F-AQ5(b)'s reason; C-7 node01CE false positive; C-8 the C-CX3 comparison dropped; C-9 the interim live-register referent (§3d) since the RTF milestone is not in the Roadmap; C-10 the golden specified as an artifact |
| Gate 2 attempt 2 (targeted blind Opus) — PASS WITH CONDITIONS | f5454a5, e350a29 | seven compiled witnesses confirm equivalence at every instant; C-1 ADR-0029 D7's "order among themselves is FREE" is false and guest-observable (a reversed loop diverges on attach-linked channels, 321 of 600 clocks) — an AMENDMENT to ADR-0029 D7, its own ratification act, and a convention row; C-2 the invariant split into soundness (every instant) and completeness (conditional on the write ordering); C-3 the three exits into 000 separately (001→000 and 101→000 are quiescent on the exit clock); C-4 sizeof measured unchanged (the byte lands in padding), `fifty-seven` is the field count, eight hits; C-5 obligation 6 completed (DMA enable after a refused direct-mode write); C-6 the golden's parent hash unpinned; O-2 the goldens' home `tests/machine/frozen/` |
| Ratification (Francesco) | 689e5e2 | "i ratificate, go ahed" — ADR-0041, the ADR-0029 D7 amendment and ADR-0042 together |
| Gate 3 (Opus, `release/r0432-audio-quiescence-gate`) | d7e0a51 (goldens, parent 689e5e2), 70c02ed (the gate), b683db8 (mutations, sweep, annotations, notes) | implemented as ratified; twelve mutations caught (M8 by R0413's own frozen assertion; M1 turns 98 of R0413's checks red); one test-authoring bug (the reset check measured after `am_machine_reset`'s eight clocks) fixed; deviations D-1 (`am_chipset_init` gains the mask's line), D-2 (HAL untouched — measured three ways), D-3 (state files to Gate 5), D-4 (goldens under `frozen/`, two stale `golden/` mentions left to this clean-up); an external checkout moved HEAD mid-session — commit 1 cherry-picked, goldens regenerated from 689e5e2 and diffed identical; host proxy 8.602 → 7.743 s |
| Gate 4 | 86c01be (merge) | verify 28,324 / 0 re-run; obligations mapped; host proxy re-run 7.964 s median |
| Gate 5 | (freeze commit) | this file; the clean text; the register rows |

## The pre-clean Status block and Gate 3 annotation, verbatim

- **Status:** **RATIFIED by Francesco, 2026-09-04** — his reply "i
  ratificate, go ahed" to the summary that presented ADR-0041, the
  ADR-0029 D7 amendment and ADR-0042 together as the three pending
  decisions (recorded verbatim so the reading is his to correct). Gate
  3 follows on a release branch, goldens first. History: Proposed as a Gate 1 draft, 2026-09-04; **revised the same
  day after Gate 2 attempt 1** — blind Opus,
  `releases/R0432_Audio_Quiescence_Gate/docs/gate2_review_attempt1.md`,
  FAIL with bounded remedy: B-1 the equivalence proof was FALSE — every
  exit arc into 000 leaves `aud_percnt` stale (011→000 fires at perfin,
  so a channel enters 000 with `aud_percnt == 1`) and the idle
  self-arc's reload on the NEXT clock is exactly what a frozen R0413
  assertion checks; the predicate gains the equality the idle arc
  restores; B-2 F-AQ3's node0013 quotation was not in the corpus — a
  §6.4 failure, re-sourced from node0013's real text and node00F2;
  C-1–C-10 applied; marked "*attempt 1: Bn/Cn*"; **Gate 2 attempt 2**
  — targeted blind Opus, `gate2_review_attempt2.md`, **PASS WITH
  CONDITIONS**: B-1/B-2 closed by seven compiled witnesses; six text
  conditions applied here, marked "*attempt 2: Cn*" — the significant
  one, C-1: ADR-0029 D7's ratified "their order among themselves is
  FREE" is FALSE and guest-observably so (a reversed channel loop
  diverges on attach-linked channels and never re-converges), because
  an attach delivery lands in the same colour clock as the receiving
  channel's reload arc; the ascending order was already load-bearing
  at R0413 and R0432 adds a second dependency on it). **Ratifying this
  ADR therefore also ratifies an amendment to ADR-0029 D7 — a second
  ratification act, named as such.** **Model, read from the settings files:** the project's
  `.claude/settings.json` carries a `permissions` block and nothing
  else; `~/.claude/settings.json` carries `"model": "opus"` — Gates 0
  and 1 configured on Opus, a rule-13 deviation recorded under rule 14;
  Gate 0 escalates Gates 2 and 3 to Opus in their own right. Release
  document: `releases/R0432_Audio_Quiescence_Gate/R0432_Audio_Quiescence_Gate.md`.
- **Date:** 2026-09-04.

### Gate 3 annotation (2026-09-04) — appended, the ratified text above unchanged

Recorded under Gate Model Policy rule 14. Branch
`release/r0432-audio-quiescence-gate`, two commits (`d7e0a51` the
goldens, `70c02ed` the gate), cut from `main` at `689e5e2`; not merged,
not pushed, **not frozen** (Gates 4 and 5 remain separate). Full
detail: `releases/R0432_Audio_Quiescence_Gate/docs/gate3_implementation_notes.md`;
the specification, written before any code:
`.../specs/audio_quiescence_implementation.md`.

**Outcome.** D1–D5 implemented as ratified. Fifteen goldens generated
from the pre-change engine and reproduced BYTE FOR BYTE afterwards
(101,300 records, zero differences). `verify` 28,320/0 against a
baseline of 28,205/0 at `main` — the delta is exactly the new suite's
115 checks, so no frozen suite moved. R0413's 230 checks green and
`test_audio_dma.c` unmodified. R0396 non-interference trace identical
pre and post at both offsets (35,258 records each). R0365's guest
bit-identity assertion unchanged (26,916,013 steps, 134,782,603 colour
clocks). Host proxy: **8.602 s → 7.743 s** (median of three each,
Release, same session), a saving of **6.37 ns/CCK of 63.82**, against
D5 obligation 8's expectation of ≈ 7.0.

**Deviations (rule 14).**

- **D-1 — `am_chipset_init` gains the mask's line too, although D2
  names reset only.** `am_chipset_init` does not call
  `am_chipset_reset`; it memsets and then writes every field whose
  canonical value is not zero (`pot_open`, `pot_pin`, `joy_pins`,
  `ser_rxd`, `ser_rx_prev`). A mask of 0 after init would still be
  SOUND and would converge after one colour clock, but D1's own
  placement argument — two machines in the same state carry the same
  mask — is what makes the sibling line necessary. Same file, same
  field, one line. Its own mutation (M7) is in the table.
- **D-2 — `src/hal/rpi4/main.c` and `mmu.h` are NOT edited.** D5 puts
  them in bounds so that the MEASURED figure, whatever it is, is what
  they state. Measured: `sizeof(am_machine_t)` **UNCHANGED at
  1,319,000** and `sizeof(am_chipset_t)` at **8,056**, on host gcc, on
  `aarch64-linux-gnu-gcc` and in the `aarch64-none-elf` cross build —
  the byte lands in existing padding, confirming *attempt 2: C-4a*.
  There was nothing to correct, and editing them would have been a
  change with no reason.
- **D-3 — the two state files are NOT touched at Gate 3.** D5's
  §3d/live-register rows (the ascending-order convention, the RTF-3
  target-figure row) are Gate 5 closure text by the release document's
  own Gate plan. Recorded so Gate 5 does not find them half done.
- **D-4 — one internal inconsistency in this ADR, disclosed rather
  than silently resolved.** D4 names the goldens' home
  `tests/machine/frozen/` twice, with the reason that closes *attempt
  2: O-2*; D5's file list and Consequences still say
  `tests/machine/golden/`, the pre-condition-pass wording. Gate 3 used
  `tests/machine/frozen/` — the later, reasoned text. The two stale
  mentions are Gate 5's clean-text step.

**Renderings the ADR did not fix (§6.4, least invented state).** R-1
the field's offset (after the audio block); R-2 the DMACON guard is one
clause, not R0417's three, and why; R-3 the AUDx clear sits BEFORE the
inner switch, the only position that covers AUDxDAT's early return;
R-4 `aud_requiet` is a function, so the predicate exists exactly once;
R-5 the golden's home (D-4 above); R-6 a scripted write lands before
the colour clock's `am_bus_elapse` and the record is taken after it;
R-7 the init line (D-1 above); R-8 the suite compiles under
`-DAM_R0432_PREGATE` against an engine with no `aud_quiet`, which is
how the goldens were produced and how anyone can re-derive them from
the parent commit.

**Mutations.** All twelve of D5 obligation 10's list applied and
caught — nine by the goldens and the invariant, two by the direct
reset/init checks, one by the compiler. **One survived on the first
pass and exposed a test-authoring bug**: "reset leaving the mask 0" was
invisible because the check was taken after `am_machine_reset`, whose
CPU reset-vector fetches cost eight colour clocks and re-derive the
mask before any assertion can see it. Fixed by asserting directly after
`am_chipset_reset`, with no colour clock in between — which is what
obligation 2's word "directly" means, and what *attempt 2: C-2*
anticipated.

**No MC68000 behaviour was uncertain at any point**; §6.4's
stop-and-flag rule was not triggered. **No Bare-Metal Target Validation
was performed or simulated** — obligation 9 remains owed to RTF-3's
shared campaign, Francesco's session alone.