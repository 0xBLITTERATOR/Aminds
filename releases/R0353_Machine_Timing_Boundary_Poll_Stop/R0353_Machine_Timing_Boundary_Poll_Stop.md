# Release R0353
## Machine Timing — Boundary Poll, Clause (ii), the STOP State, X-C7

**Release ID:** R0353
**Status:** GATE 3 — implementing ADR-0015 Decisions 10/11 (the second
implementation half). ADR-0015 is Accepted subject to Francesco's
ratification; both Gate 2 passes evaluated these decisions explicitly
(no new Gate 2 is due — this Release implements reviewed decisions).
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9)
**Manifest Version:** 1.3 · **Roadmap Version:** 1.3
**Date opened:** 2026-08-23
**Configured model (No Magic, Sec 7.2):** session `claude-fable-5[1m]`
(Francesco's CLI choice); design-phase pin closed at R0352. Gate 3 via
`gate-new-mechanism-implementation` (Opus), extending R0352's recorded
mechanism to the second half — new CPU state (`stopped`) keeps this
under rule 13.

# 1. Purpose

Close ADR-0015: the boundary poll (H-7's convention), step clause (ii),
the STOP state (ADR-0012's "both halves together", both landing here),
X-C7 (autovector entry cost as a numbered convention), level-7 edge
detection, and Table 6-3's priority note — plus the structural
confirmation ADR-0013 Decisions 5/6 owe against the implemented bus
path.

# 2. Scope

In: `am_chipset` presented-level state + `am_chipset_ipl`; `am_cpu`
`stopped` flag + `handle_stop` edit + X-C7 publication inside
`am_cpu_request_autovector_interrupt`; `am_bus` previously-presented
level; `am_machine_step` clauses (i)/(ii) completing the step
definition; tests; the R0324-style re-verification. Out: any real
interrupt source (Paula), the E-clock model (H-6 open, CIA work),
exception priority beyond the trivial boundary case, trace.

# 3. Gate trail

Gate 0/1: this document + specs/ (below). Gate 2: covered by ADR-0015's
two-pass review (Decisions 10/11 evaluated; "both halves together"
verified to the letter). Gate 3: Opus via
`gate-new-mechanism-implementation`. Gate 4: orchestrating session
re-runs verify clean + spot review + the structural confirmation.
Gate 5: freeze.
