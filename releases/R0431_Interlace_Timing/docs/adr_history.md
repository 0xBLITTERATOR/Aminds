# ADR-0040 — drafting and review history (moved out of the ratified text at Gate 5)

**Why this file exists.** Francesco's ratification note (§4, "At Gate 5,
produce a clean ratified text") asked that ADR-0040 read as decisions,
alternatives and consequences, with the three Gate 2 attempts, the
ratification conditions' provenance and the Gate 3 annotations kept
here instead — Manifest §7.4/§8.3 (a decision understandable
independently of its author) and Roadmap §3. Nothing decided is only
here: every decision, amendment and convention stands in
`docs/adr/0040-interlace-timing.md`; this file records how the text got
there. The full reviews are `gate2_review_attempt1.md`,
`gate2_review_attempt2.md`, `gate2_review_attempt3.md`; the Gate 3
account is `gate3_implementation_notes.md`; Francesco's ratification
note is `PROMPT_1_Ratify_ADR0040.md`; the Gate 4 report is
`../tests/host/validation_report.md`.

## Timeline (all 2026-09-04)

| step | commit | what changed in the ADR |
|---|---|---|
| Gate 0 record, release document, Gate 1 draft | 460fd82 | D1–D6 as first drafted: unconditional per-CCK publication; `timing->lof` read directly by the chipset; ADR-0015 declared "not touched" |
| Gate 2 attempt 1 (blind Opus) — FAIL, bounded | f70757d | B-1 ADR-0015 Decision 4 named as amended, the (0)–(3) order written out, `am_bus.h` in bounds; B-2 ADR-0013's "explicit line-count interface, never a hidden flag" confronted — `am_timing_field_is_long` added and the chipset made to use it; B-3 two quotations restored to the corpus text (node005C's "the correct list … an interrupt to the 680x0"; node0069's "interlaced or non-interlaced"); B-4 the model statement corrected — the user file pins Opus, a rule-13 deviation for Gates 0/1 recorded; B-5 seven sites added to D6's bounds, the parity spellings added to the sweep, `CORRECTNESS_CAMPAIGN_STATE.md` named as a second state file; C-1 fifteen call sites not seventeen; C-2 the no-latency statement; C-3 per-line publication weighed, the status decided; C-4 obligation 9's count 141,875; C-5 the H-1 block re-worded not preserved; C-6 the invariant argument split; C-7 obligation 10 to node005C's own technique; C-8 the listing's normalisation disclosed; C-9 the two harmless hits named; C-10 `am_timing.h`'s two notes named; C-11 H-1's trigger in both files; C-12 the ADR's model line; C-13 the "313 unreachable" code sentence |
| Gate 2 attempt 2 (blind Opus) — FAIL, bounded | d81d4a5 | B-1 `test_denise_sprites.c` (its own copy of the hires listing) into bounds; B-2 ADR-0025 Decision 1's "313 unreachable" clause into Amends; B-3 `312`/`262`/BPLCON0-value sweep terms, CC-21's "VSTOP >= 312" and the POT stage's 262−7=255 identity found — a convention C-IL6 drafted for the POT wrap; C-1 the timing suite's parity sites as a rule; C-2 obligation 3's anchor scoped; C-3 the accessor takes the three siblings' `static inline` shape and NULL contract; C-4 the rendering rule declared, one inserted period removed; C-5 the state-file trigger quoted as it stands; C-6 the bench sentence scoped; C-7 CIA-B TOD per line; C-8 the Copper aliasing worded exactly; C-9 the "flop toggled before the comparison" mutation; C-10 ADR-0025 Alternative C confronted; C-11 the §15.7 trio; O-1 node0022's "A D( E )" as the §15.6 answer; O-5 step (0) has no bypass; O-10 the parity oracle as F-IL3's check |
| Gate 2 attempt 3 (targeted blind Opus, C-IL6 only) — FAIL for the item; ADR at PASS WITH CONDITIONS once remedied | 4284f62 | C-IL6 struck: the wrap is transcribed (node0186 "Nothing in the system prevents the counters from overflowing (wrapping past a count of 255)") and already ratified by ADR-0033 in-screen on PAL; ADR-0033 named in Amends with its "which is why" sentence narrowed; the Consequences bullet re-worded as a sourced consequence with ADR-0033's owner/trigger; `test_ports.c`'s two "263" hits re-dispositioned from "false positive" to claim corrections |
| Ratification WITH CONDITIONS (Francesco) | 356154a | C-R1 obligation 11 (the frozen R0375 measurement, bare-metal, his execution — worded as a hand-off); C-R2 step (0) publish-on-change, verified properties (i)–(vi), comparison against the clock's own `lace` rather than a bus shadow (the deviation from the letter of the condition and its reason recorded in D3); his §4: H-9 named in obligation 6; `frame`-as-proxy and 70,824/59,605 sweep terms; the NTSC per-field total 59,832/59,833; status propagation decided; assertion rewrites separated in the release document; this history file scheduled |
| Gate 3 (Opus, `release/r0431-interlace-timing`, merged dd550d6) | e867e27 … 22bd986 | implemented as written; renderings R-1 (fields last, 24 → 32 bytes, `am_machine_t` 1,319,000), R-2 (`x ^ 1u`), R-3 (`AM_CHIPSET_BPLCON0_LACE`), R-4 (braced case), R-5 (fields measured wrap-to-wrap); deviations D-1 (`mmu.h`), D-2 (five sweep-found sites inside named files), D-3 (state files left to Gate 5); two suite gaps found by mutation and closed (the "setter after the tick" mutation; the reset assertion on a clean clock); the sweep at 1,039 hits, all dispositioned; performance pattern noted, unchanged: `den_tick`, `aud_tick`, `ser_tick` have no entry gate |
| Gate 4 | dd550d6 | verify 28,205 / 0 re-run independently; obligations 1–10 mapped; obligation 11 handed off (host context: 0.884× Debug, 4.446× Release on the development host) |
| Gate 5 | (freeze commit) | this file; the clean ratified text; the register rows; the freeze |

## The pre-clean Status block, verbatim

The paragraph below is the ADR's Status bullet as it stood at the merge
of Gate 3 (commit dd550d6), before the Gate 5 clean-up. It is kept so
the inline "*attempt n: Bn/Cn/On*" markers, which the three blind
reviewers used to verify closures, remain traceable.

- **Status:** **RATIFIED WITH CONDITIONS by Francesco, 2026-09-04** —
  in writing (`PROMPT_1_Ratify_ADR0040.md`: "I ratify ADR-0040. The
  mechanism is accepted: the three flops … the field-length rule, the
  free-running NTSC line flop, and the VPOSR composition from the
  flop"), with his own independent arithmetic recorded there (the
  four-field pattern, 238,875 vs 238,874, the 313-line count, the vpos
  312 aliasing) and **two conditions applied in this text before Gate
  3: C-R1** (obligation 11 — the release is measured with the frozen
  R0375 method) **and C-R2** (step (0) becomes publish-on-change, with
  the property verification recorded in D3). His §4 observations
  (obligation 6's H-9 dependency; two sweep gaps — `frame` as a
  temporal proxy, the literals 70,824/59,605; the NTSC long field's
  non-fixed CCK total; assertion rewrites separated from comment
  corrections in the release document; the status-propagation
  precedent decided; a clean ratified text at Gate 5 with the attempt
  history moved to `releases/R0431_Interlace_Timing/docs/adr_history.md`)
  are applied where they touch this text and owed at Gates 3/5 where
  they do not. History: Gate 1 draft 2026-09-04; **revised
  2026-09-04 after Gate 2 attempt 1** — blind Opus,
  `releases/R0431_Interlace_Timing/docs/gate2_review_attempt1.md`,
  returned FAIL with bounded remediation: five blockers B-1–B-5 (two
  ratified ADRs amended without being named; one "verbatim" quotation
  not in the corpus; the model statement wrong; D6's bounds
  incomplete), thirteen conditions C-1–C-13, the mechanism D1–D4
  verified correct item by item — all applied in this revision, marked
  "*attempt 1: Bn/Cn/On*"; **Gate 2 attempt 2** — blind Opus,
  `gate2_review_attempt2.md`, FAIL with bounded remediation: three
  blockers B-1–B-3 (a second frozen suite runs the interlaced listing;
  ADR-0025 Decision 1's "313 unreachable" clause unnamed; the sweep
  terms could not reach 312/262, behind which the POT counter's
  263-line wrap hid), eleven conditions C-1–C-11, the mechanism
  verified correct a second time, attempt 1's items checked closed one
  by one — all applied in this revision, marked "*attempt 2: Bn/Cn/On*";
  the reviewer asked for one targeted blind re-review of C-IL6 alone;
  **Gate 2 attempt 3** — targeted blind Opus, `gate2_review_attempt3.md`,
  C-IL6 FAIL: the wrap is transcribed, not a convention — node0186
  says "Nothing in the system prevents the counters from overflowing
  (wrapping past a count of 255)" — and ADR-0033 already ratified it,
  in-screen, on PAL (B-1, B-2); the `test_ports.c` "263" hits were the
  item's own live site, dismissed on a false description (B-3); C-1–C-3;
  attempt 2's other thirteen items verified closed at HEAD — the
  remedy applied in this revision, marked "*attempt 3: Bn/Cn/On*":
  C-IL6 dropped, ADR-0033 named in Amends, the bullet re-worded as a
  sourced consequence; the reviewer's own standing statement: with
  this item remedied ADR-0040 stands at PASS WITH CONDITIONS).
  **Model, read from the settings files and not assumed (*attempt 1:
  B-4, C-12*):** `.claude/settings.json` carries a `permissions` block
  and nothing else; `~/.claude/settings.json` carries `"model":
  "opus"` and no `fallbackModel` or `effortLevel` key — so Gates 0 and
  1 were CONFIGURED to run on Opus, not on rule 13's Sonnet: a rule-13
  deviation, recorded here per rule 14 and not corrected by a re-run
  (`CLAUDE.md`: model changes are never a reason to stop). Gate 0's
  dependency analysis escalates Gates 2 and 3 to Opus. Release
  document: `releases/R0431_Interlace_Timing/R0431_Interlace_Timing.md`.
  **GATE 3 ANNOTATIONS (2026-09-04, rule 14, in place — this ADR is
  ratified and is not rewritten; the Gate 3 record is
  `releases/R0431_Interlace_Timing/docs/gate3_implementation_notes.md`,
  the specification
  `releases/R0431_Interlace_Timing/specs/interlace_timing_implementation.md`):**
  D1–D4 were implemented as written, and the mechanism needed no
  reinterpretation. **Four renderings** the ADR left open (R-1 the three
  fields go last in `am_timing_t`, in D1's order — the measured growth
  is 24 → 32 bytes and `am_machine_t` 1,318,992 → **1,319,000**, the
  compiler's figures; R-2 the toggles are spelled `x ^ 1u` on a
  `uint8_t`; R-3 one named macro `AM_CHIPSET_BPLCON0_LACE` rather than a
  bare `0x0004u` in a header, which moves LACE into the named
  consumed-field set; R-4 a braced `case` block for the VPOSR query's
  two locals). **One deviation, D-1:** `src/hal/rpi4/mmu.h` carries the
  same `sizeof` figure in prose and is edited too, although D6's bounds
  name only `main.c` — `main.c`'s own assertion message instructs
  updating both. **Five sites the D6 sweep found beyond its enumerated
  list, all inside files D6 names**, corrected as claim corrections and
  recorded in the notes (D-2): `am_chipset.h`'s beam-read doc block
  ("LOF constant 0 (interpretation I-6)"), the BPLCON0 write case's
  "the rest … still consumed by nothing" list, the audio block's
  "C-12/I-6 stored-not-consumed shape" label, the POT stage's "one
  frame" sentence, and `test_denise_playfield.c`'s NTSC line-length
  message naming vpos parity as the MECHANISM. **Mutation testing found
  two real gaps in the acceptance suite** (not in the implementation):
  D6's "setter after the tick" mutation SURVIVED until an assertion for
  D3's own boundary claim — a BPLCON0 write on a field's LAST colour
  clock is seen by that field's wrap — was added; and the reset
  assertion ran on an already-clean clock, so a deleted `lof = 0u` line
  failed nothing until a dirty-state reset check was added. Both are
  now caught, along with every mutation D6 lists. **Obligation 11 is
  NOT performed here** (Gate 4's, and its target measurement is
  Francesco's alone), and the release is not frozen.

## The pre-clean ADR text

The complete pre-clean text (765 lines, every inline marker in place) is
recoverable as `git show dd550d6:docs/adr/0040-interlace-timing.md`.
