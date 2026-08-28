# R0414 — Grid Anchor Corrective

**Status:** FROZEN — **Date:** 2026-08-28 —
**New ADR:** ADR-0030 (Proposed; amends ADR-0028 and ADR-0025 D6) —
**Authorized by Francesco in writing** ("Procedi con la release
correttiva come proposta. Tratta test_chipset_slot_grid.c come test
case primario del Gate 3").

## Scope

Re-anchor the fixed DMA slot grid to Figure 6-9 AS READ (refresh
$01-$05 + CC-24; disk $07-$0B; audio $0D-$13; sprites $15-$33;
$35/$37 free), re-spell everything normative that carries the old
anchors (the sweep's live class, including `CMakeLists.txt:1482`
found by the Gate 2 bare-pattern re-sweep), amend the two ratified
ADRs in the project's in-place annotation convention, and rewrite
the two grid suites — `test_chipset_slot_grid.c` FIRST and primary.

## Explicit non-scope

- **R0410's bitplane fetch pattern is NOT reopened** (its own
  evidence chain stands; the figure reading does not contradict it).
- **R0411's Copper parity is NOT reopened** (the corrected grid is
  still all-odd; F-13's resolution untouched).
- No arbiter, bus, memory, trace, or CPU-visible change (verified
  structurally AND empirically at Gate 2: twelve suites
  byte-identical under the change).

## Gate 0 dependency analysis and Gate Model Policy (rule 10)

No genuinely new architecture or CPU state: no new component, no
new field, no new relationship — a corrective of existing values.
**Gate 3 therefore stays on the MAIN SESSION per rule 11's
default** (recorded per rule 14), conditional on the specification
being value-complete (Gate 2's C-2, applied): Gate 3 is a
transcription. **Deviation in the safe direction, recorded:** Gate
2 ran on the escalation subagent although rule 13's trigger is
unmet — motivated by the amendment of a ratified ADR.

## Ordering note (rule 4)

R0414 integrates and freezes BEFORE the lower-numbered R0413
(paused mid-Gate-2, nothing integrated): a deliberate departure
from ID order — R0413's own design depends on the corrected
anchors.

## Gate history

- **Gate 0 (2026-08-28):** record F-GC1…F-GC5, standing on R0413's
  erratum dossier; evidence now archived in THIS release's
  `docs/evidence/` (Gate 2's C-7).
- **Gate 1 (2026-08-28):** ADR-0030 + binding spec.
- **Gate 2, attempt 1 (2026-08-28): PASS WITH CONDITIONS (eleven).**
  The central reading CONFIRMED independently: the reviewer decoded
  the figure with their own decoder, re-derived the calibration
  (finding two anchors the dossier had missed: the figure's own
  280-ns scale bar = 20 px, and the $45 leader line confirming the
  scale beyond $28), measured cells/delimiters/glyphs, verified the
  captions verbatim, KILLED the counter-hypothesis six ways
  (including the even-parity argument: the chart's admitted
  adjustment cannot have shifted the axis, because $18 and $38 must
  be even), reproduced every F-GC3 row mechanically, and proved by
  build-and-diff that twelve unrelated suites are byte-identical.
  The conditions are all record/specification/mechanics: no release
  document existed (C-1); the spec left three demonstration
  re-bases to Gate 3 (C-2 — the reviewer verified the three
  coordinates by execution); the sweep lacked bare patterns and
  missed CMakeLists.txt (C-3); ADR-0025 D6 falsified and unlisted
  (C-4); the amendment convention is IN-PLACE annotation, not
  pointer-only (C-5); the calibration argument was unrecorded and
  two figure descriptions wrong (C-6 — "clean through $27" and
  "out of frame": the fourth refresh cell is drawn IN FRAME at
  CCK −1); evidence lived in R0413's folder (C-7); the new
  structural invariant unstated (C-8); CC-24 under-sourced —
  node0042 states the four refresh slots IN TEXT (C-9); two live
  register texts need rewriting (C-10); three precision items
  (C-11). All applied. Report archived verbatim.

- **Gate 3 (2026-08-28, main session per rule 11 — recorded):**
  implemented per S-1…S-6 + S-4b/S-4c. `test_chipset_slot_grid.c`
  rewritten FIRST (15 static + 8 per-pair checks: every position,
  the sub-sprite fullness, the clamp invariant, CC-24's
  three-not-four with the why); the grid function and its history
  comment corrected; the sprite constants re-anchored;
  `test_sprite_dma` re-based exactly per S-4b (the reviewer's
  pre-verified coordinates — all expected values unchanged);
  CMakeLists' comment; the guide's fifth case; the evidence
  decoder's interlace assertion.
- **Gate 4 (2026-08-28, independent confirmation):** `verify`
  **26,614 PASS / 0 FAIL** (+9, all in the rewritten grid suite;
  test_sprite_dma at its same 180); `check_bus_discipline.sh`
  exit 0; the working diff touched exactly the seven in-scope
  files. The twelve-suite byte-identity was proven IN ADVANCE by
  the Gate 2 reviewer's build-and-diff.
- **Gate 5 (2026-08-28): FROZEN.** ADR-0030 awaits Francesco's
  ratification; R0413 resumes on the corrected grid.
