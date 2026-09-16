# ADR-0031 Amendment A1 — review and ratification history

This file holds what the clean ratified text of Amendment A1 leaves out
(Francesco's standing rule: the ratified ADR text carries decisions,
alternatives and consequences; the Gate 2 history lives here).

**Ratified:** Francesco, 2026-09-16, *"Ratifico A1 rev 6"*, revision 6.

---

## The revisions

| revision | what changed | why |
|---|---|---|
| 1 | the three-word FIFO, gated admission, per-slot sampling, the write serializer started after the first fetch | ADR-0061's Gate 2 attempt 1 (B-4) split the amendment out of R0462 into this release under §28.3 |
| 2 | the serializer starts at a full FIFO or all remaining words; the take gated on DMACON; LENGTH 0 keeps the ratified 65,536; C-F1/C-F2 reclassified as disclosures; M-11 recorded as changed | Gate 2 attempt 1's four blockers |
| 3 | the WinUAE re-arm dissent corrected; completion clears `dsk_synced`; the changed behaviours declared; A1.5 cut down | Gate 2 attempt 2's blocker and conditions |
| 4 | **the controller clocks its own write serializer** (a boundary every 112 CCK, DSKBLK one period after the last take, `am_chipset_disk_output` a query, `am_chipset_disk_write_state` added); attempt 3's conditions | ADR-0061's Gate 2 attempt 2, B-1: revision 3 let the drive clock the serializer, so a write armed with DF0 deselected, stopped or empty never completed |
| 5 | the clock keeps its phase when a start finds it running, and runs only while a write is active or a word is presented; `pending` counts write words only; the `verify` matrix pre-declared with its cut order; the false WinUAE dissent removed | Gate 2 attempt 4's blocker (§6.4) and its two conditions |
| 6 | attempt 5's four conditions and five minors: the re-arm is **not** continuous for the drive; the clock's start and the in-tick order stated; the re-arm test cost counted; writes tested at 112 CCK only | Gate 2 attempt 5, PASS WITH CONDITIONS |

## The Gate 2 attempts

| attempt | model | verdict | what it found |
|---|---|---|---|
| 1 | blind, Opus | **FAIL** | a write armed inside the slot window underran; a DMACON suspend made both "unreachable" counters reachable; LENGTH 0 silently changed a validated behaviour; three evidence claims not carried by the pinned sources |
| 2 | blind, Opus | **FAIL** | one narrow evidence blocker (WinUAE's write re-arm does clear; the cited return is unreachable), with the rules confirmed by the reviewer's own independent model |
| 3 | blind, Opus | **PASS WITH CONDITIONS** | four conditions: the take's outcomes nested under its gate, a runnable A1.5 matrix with a PAL oracle, the two inferences registered, real alternatives in A1.8 |
| 4 | blind, Opus | **FAIL** | §6.4: the "WinUAE stalls with every drive deselected" dissent was false — `disk.cpp:4665-4671` runs the write with no drive selected. Conditions: the clock's phase at a re-arm, and a `verify` matrix about 5× its budget |
| 5 | blind, Opus | **PASS WITH CONDITIONS** | no blocker; the reviewer's own model found 0 errors over more than 10⁹ cases. Four text and test-plan conditions, applied in revision 6; the reviewer required no re-review |

Every finding is dispositioned in
`gate2_attempt{1,2,3,4,5}_disposition.md`, and each review is reproduced
verbatim in `gate2_review_attempt{1,2,3,4,5}.md`.

## The session's own errors, recorded

- **The false WinUAE dissent** (attempts 4 and ADR-0061's attempt 3). The
  session stopped reading `disk.cpp` at `:4664` and recorded a stall that
  the next seven lines contradict. It reached two ADRs, the evidence file,
  two dispositions and the state file before both blind reviews caught it
  independently. Corrected everywhere, with correction notes left in place
  rather than rewritten history.
- **Two rounds of defects introduced by repairs** (ADR-0061's attempts 4 and
  5, which also touched A1): an emulator characterisation broader than the
  code, and a criterion naming an instrument that could not run it. The
  pattern is recorded because it is the one that recurs: claims written
  furthest from the code that must satisfy them.

## Annotations owed at Gate 5, now carried

1. **A1.5's disarm-then-arm count is wrong** (found at Gate 3, 2026-09-16).
   A1.5 states ≈ 7.6×10⁴ cases where its own enumeration —
   33 arming CCKs × 6 offsets × 8 gaps × 16 phases × 3 lengths × 2 orders —
   multiplies to **152,064**. A totals-only slip: no rule and no case
   changes, and the ratified text stands. The Gate 1 specification carries
   the corrected figure, and Gate 3 ran the full enumeration.
2. **Contiguity is stated unqualified in A1's steady-state paragraphs**
   (from ADR-0061's Gate 2 attempt 6 blast-radius sweep). A1's own Register
   row discloses that a re-arm's pre-start gap leaves disk positions
   unwritten, so A1 read whole is consistent; read in isolation, those
   paragraphs are not. **The qualifier:** words are stored contiguously in
   any transfer that is not re-armed mid-way; a write re-armed while active
   usually leaves a gap before its new start (about 94 % of phases, Gate 2
   attempt 5's model), and ADR-0061 D5.2 decides what the drive does with
   it.

## What the rules cost to establish

Four analysis sweeps, each committed under `docs/analysis/`:
`fifo_rule_sweep.c` (revisions 2–3), `fifo_rule_sweep_rev4.c` (the
controller clock), `fifo_rule_sweep_rev5.c` (the re-arm phase rule, 9.7
million cases), and Gate 3's own oracle inside `tests/machine/test_disk_fifo.c`.
Gate 4 then matched the unit against that oracle on **6,607,216 cases**
across every drive cadence from 100 to 120 CCK
(`gate4_full_matrix.txt`).
