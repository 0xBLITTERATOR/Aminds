# R0405 — CIA Architecture

> *(R0502, 2026-09-29 — the Frozen Reference disposition sweep, Roadmap v2.0 §9B step (1): the status line below (*OPEN, at Gate 2 (re-attempt)*) is stale. §2 of this document records the Gate 2 outcome — FAIL, then PASS WITH CONDITIONS, all applied — and *"frozen on that basis per ADR-0021's precedent"*; ADR-0022 revision 2 was re-ratified by Francesco (its own status line). **Disposition: FROZEN.** No other line is edited.)*

**Status:** OPEN, at Gate 2 (re-attempt) — **Date:** 2026-08-26 —
**New ADR:** ADR-0022, revision 2 (the 8520 CIA pair).

This is an **architecture-only release**: its deliverables are
ADR-0022 and `docs/cia_architecture.md` (the Gate 1 design). No
production source changes here — implementation is staged by the
subsequent releases, which **inherit this release's Gate 2** (the
Gate Model Policy decides escalation once at Gate 0; R0405's Gate 0
flagged genuinely new architecture — the first device model, new CPU
state for the RESET re-route, a new memory→chipset attach — and the
independent review is that escalation; the implementing releases'
Gates 3-5 follow the policy's ordinary rules).

## 1. Why it exists

The Custom Chipset milestone's component order opens with the CIAs
(Roadmap v1.3 §9 scope; v1.4-proposal ordering). The 8520 pair is the
first real device model and the first component whose output (OVL)
the machine already consumes; ADR-0016 Decision 5 left this milestone
an explicit obligation (re-route the RESET overlay assertion through
CIAA) that this architecture discharges.

## 2. Gate history — including a FAIL, on the record

- **Gate 0 (2026-08-26):** dependency analysis flagged genuinely new
  architecture → escalated Gate 2 per the Gate Model Policy and the
  R0398 rule (independent review BEFORE freeze).
- **Gate 1 (2026-08-26):** `docs/cia_architecture.md` + ADR-0022
  revision 1 (Proposed). Francesco ratified revision 1 in writing the
  same day, review still in flight.
- **Gate 2, first attempt (2026-08-26): FAIL.** The independent
  review (fresh-context subagent, Opus) returned three blocking
  findings and eleven conditions. The blocking three: (F-1) revision
  1's reset convention CC-4 contradicted AHRM node0153, which
  documents the 8520 reset state — timer latches reset to **$FFFF**,
  not zero; (F-3) the "belt-and-braces" overlay kept ADR-0016 D5's
  obligation undischarged and left post-RESET state real hardware
  cannot occupy; (F-4) the memory→CIA routing path assumed by the
  design does not exist in the code. All fourteen conditions were
  applied as ADR-0022 revision 2 and design revision 2.
- **Gate 2, re-attempt (2026-08-26): PASS WITH CONDITIONS.** All
  three blockers verified genuinely discharged by a fresh-context
  reviewer (who re-derived the node014B transposition independently
  and confirmed the routing acyclic). Ten new conditions, none moving
  the seven decisions — the largest: `reset_line`'s writer discipline
  stated in full (two writers, both inside the CPU module; the
  machine only reads — `stopped`'s invariant kept), CRB INMODE=11
  corrected (a *level* gate on an idle-high CNT: fires as mode 10),
  the counter's reset value named as interpretation I-2 with its
  observable, CC-5 restricted to genuine silences (enumeration
  currently empty) with a separate §24.3 deferral list, the
  existing-test casualty list corrected to `test_memory_map.c:715`
  alone plus a two-behaviour coverage obligation, and the Gate Model
  Policy statement fixed (implementing releases' Gate 3 on Opus per
  rule 13; Gate 2 inheritance recorded as a deliberate rule-10
  extension for Francesco's approval). All ten applied same day;
  both review reports archived verbatim in `docs/`.
- **Revision 2 + condition pass returns to Francesco for
  re-ratification** (revision 1's ratification is recorded, not
  carried over silently). Status: Accepted subject to
  re-ratification; frozen on that basis per ADR-0021's precedent.

## 3. Erratum against R0404 (recorded here per §30.9; the frozen
R0404 folder is not edited, per §11.2)

R0404's research record states "Appendix F fetched complete this
session." **That claim was false.** Five children of node014C
(Interface Signals) were never fetched: 014F (R/W), 0150 (RS3-RS0),
0151 (DB7-DB0), 0152 (IRQ), 0153 (RES). All five are on-point for
questions R0404's successors turned into conventions, and one of them
(node0153) contradicts the convention it should have preempted
(revision 1's CC-4). The five nodes were fetched and verified at Gate
2; the link graph has now been swept to its leaves (the only other
on-point uncached reference, example listing node02E1, is also now
cached; every remaining reference is an outbound cross-reference —
connector pinouts, the master index, and node01A0, a chapter-8
cross-reference to Paula's RS-232 port, which node013E itself puts
outside the CIA). R0404's transcription accuracy
was independently spot-checked at six points and found verbatim; the
defect is completeness, not accuracy. The milestone state file
carries the same erratum notice.

## 4. Deliverables

- `docs/adr/0022-cia-8520-pair.md` (revision 2) — seven decisions:
  one model/two instances; chipset ownership (argued, with the
  no-pointer constraint); explicit memory→chipset attach + documented
  decode + CC-1 restated + node014B as paired transposition; machine-
  time clocking (E = CCK/5 exact, TOD events, CC-2 with beam-lock
  consequence, CC-3 permanent); complete quoted semantics + node0153
  reset transcription + CC-5 partiality rule; OVL derived from CIAA
  with the RESET re-route (ADR-0016 D5 discharged, new
  `am_cpu_t.reset_line` state); `/IRQ` observable-unconsumed with the
  successor scope re-cut into two single-source releases.
- `releases/R0405_CIA_Architecture/docs/cia_architecture.md`
  (revision 2) — the Gate 1 design, §17.6 accuracy classifications
  included.

## 5. Validation

Architecture-only: host validation is the Gate 2 independent review
itself (first attempt FAIL + re-attempt), plus the six-point verbatim
spot-check of R0404's transcriptions performed by the reviewer.
Acceptance criteria for the *implementing* releases are §7 of the
design document. `tests/`, `host/`, `target/` below record their
non-applicability in R0404's own precedent.
