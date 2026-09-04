# R0434 — Serial quiescence gate (RTF-3, third release)

**Status:** **FROZEN (Gate 5), 2026-09-04.** Gates 0–5 complete.
ADR-0043 ratified and implemented per D1–D5; merged to main at 40d83c6;
verify 28,567 / 0 (`test_serial_quiescence` 105 checks; eighteen goldens
under `tests/machine/frozen/`). Host-side; the target figure is owed to
RTF-3's campaign (Francesco's). The clean ratified ADR text was produced
at this gate; the attempt history is `docs/adr_history.md`.
**Date opened:** 2026-09-04, on session 2's finding: the gated machine's
remaining idle cost above the floor (84.6 ns/CCK on the target) is
essentially the ungated serial engine (87.7 ns/CCK measured in session
1). **Milestone:** Real-Time Fidelity Recovery, RTF-3. **ADR:** ADR-0043
(Gate 1), blind-reviewed (Gate 2), ratified before implementation;
annotates ADR-0032 in place. **Model policy:** Opus for Gates 2 and 3.
**Ground truth:** AHRM node01A1–node01A5, node003D/E (via R0417's
F-SR1–F-SR5 and ADR-0032); the model's ratified arcs. Gate 0 record:
`docs/research_gate0.md`.

## Objective

Stop evaluating the serial transmitter when it is at rest and the
receiver when it is hunting on an unchanged pin, with **no observable
difference at any instant**: the transmitter's rest arc only zeroes an
already-zero count; the receiver's hunt on an unchanged pin only
rewrites its previous sample with the same value.

## Scope

IN: the two-bit mask; its invalidation at the SERDAT write and at the
RXD seam; its re-derivation after each arc; the early return in
`ser_tick`; the serial-state golden from the unmodified engine; the host
figure; the ADR-0032 annotation.

## Exclusions

Any change to the arcs, the interval, the sampling phase (CC-28), the
SERDATR composition or UARTBRK's pin mask; the input bridge; other
engines; the build reserve; the target measurement (RTF-3's campaign,
Francesco's).

## Constraints

§7.3, §6.4, §7.2, §6.5; determinism; invariance: R0417's 111 checks
unchanged and green (the keyboard suites do not use this seam — they
feed CIA-A's SP/CNT — and are unaffected by construction). The gate is an equivalence, proven by the
golden, not asserted.

## Expected behaviour

The R0362 guest (no serial traffic) runs with `ser_tick` returning at
its first line on every colour clock; host `timed68k` falls by about
the `NO_SERIAL` variant's 1.25 ns/CCK (the host under-weighs this
engine; the target figure is the point); R0417's suite, including its
break loopback and its two-machine determinism run (the seam's heaviest
client), produces byte-identical serial-state goldens.

## Completion criteria

Gate 0 (complete); ADR reviewed and ratified; Gate 3 with goldens
first; Gate 4 green; Gate 5 freeze with the host figure and the target
figure owed to RTF-3's campaign (session 3 or later).

## Machine configuration baseline (Manifest §10.2)

Unchanged.

## Gate plan

- **Gate 0 (2026-09-04, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-04, complete):** ADR-0043 drafted.
- **Gate 2 (2026-09-04, in progress):** attempt 1 blind Opus — FAIL
  with bounded remediation, the mechanism verified: B-1 the keyboard
  suites do not use the RXD seam (a wrong fact behind one scenario and
  one mutation detector); B-2 the ordering decision is ADR-0032 D7 and
  the quoted sentence was the code comment's; C-1–C-8 (function name,
  CC-28, two empty sweep terms, the structural decision recorded, both
  reset paths, the host base, the 372-clock window, D2 precision).
  Attempt 2 (targeted) — PASS WITH CONDITIONS: the mechanism untouched
  and re-derived; the two blockers' missed sites and six text conditions
  applied. **Handed to Francesco for ratification.**
- **Gate 3 (2026-09-04, complete):** Opus on
  `release/r0434-serial-quiescence-gate`: c1225e1 the suite and eighteen
  goldens from the unmodified engine (parent 0f2d9b7), 16772fa the gate,
  9d5df8e mutations/G9/sweep/annotations/notes; three equivalent mutants
  found among the predicate terms and pinned; deviations D-1–D-5. Notes:
  `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-04, complete):** independent verify 28,567 / 0;
  obligations mapped; host proxy re-run 3.120 s; bounds audited. Report:
  `tests/host/validation_report.md`.
- **Gate 5 (2026-09-04):** FROZEN. Merged to main (40d83c6). Clean
  ADR-0043 text; `docs/adr_history.md`; state file: opener, the RTF-3
  target row for R0434, §3d row, ledger.
