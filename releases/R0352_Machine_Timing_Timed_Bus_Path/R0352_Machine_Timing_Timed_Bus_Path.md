# Release R0352
## Machine Timing — The Timed Bus Path (design phase)

**Release ID:** R0352
**Status:** IMPLEMENTATION (Gate 3) — ADR-0015 Accepted subject to
Francesco's ratification, under his continuation instruction of
2026-08-23; Gate 2 complete (two independent Fable passes, both PASS
WITH CONDITIONS; merged union of 13 items applied); **Gate 1 complete**
(specs/: `timed_bus_path_semantics.md`, `accuracy_classification.md`,
`validation_strategy.md` — union item 12). **Gate 3 model decision,
recorded per both reviews (P2-R1): Opus via
`gate-new-mechanism-implementation`**, with main-session fallback only
on confirmed unavailability, recorded.
**Milestone:** Machine Timing (Roadmap v1.3, Sec 9)
**Manifest Version:** 1.3 · **Roadmap Version:** 1.3
**Date opened:** 2026-08-23
**Configured model (No Magic, Sec 7.2):** repository pin `fable`
(fallback `opus`); session on `claude-fable-5[1m]` set by Francesco at
the CLI; `effortLevel: "xhigh"` per `~/.claude/settings.json` (the
xhigh/"Max" naming discrepancy flagged at R0326 remains open).

---

# 1. Purpose

Decide and record the timed bus path — the mechanisms ADR-0013
deliberately deferred: Memory's bus attachment, the grant loop, the
executing machine step (clauses (ii)–(iii)), the boundary charge, and
obligations (a)–(i). This is the milestone's remaining architectural
component; the instruction-timing data rollout it depends on completed
at R0351 (1,164/1,164 rows publishing).

# 2. Deliverables of this phase

- `docs/gate0_bus_path_design_record.md` — the evidence base: the
  obligation inventory, three code-level findings (the wiring-pointer /
  cross-instance-memcmp collision; the `const` usage measurement; the
  absence of a STOP state), and the primary-source transcriptions (the
  32-bit word order settled by the UM's own text; H-6's Appendix B
  limits; H-3's parity from Figure 6-9's structure).
- `docs/adr/0015-timed-bus-path.md` — Proposed: 13 decisions, including
  the two-Release implementation split (R0352 bus path + clause (iii) +
  reset; R0353 poll + clause (ii) + STOP), three new registered items
  (X-C6, X-C7, X-P15), and the refined determinism contract.
- Gate 2: two independent Architecture Review passes
  (`gate-architecture-review` on Fable per the design-phase override;
  the second pass run blind per this project's established Gate 2
  practice), saved verbatim in this folder's `docs/`, with the merged
  condition set presented to Francesco for approval.

# 3. What this phase does NOT do

No implementation. No code change outside `docs/` and this Release
folder. `am_cpu.h`, `am_memory.*`, `am_machine.*`, `am_timing.*`,
`am_chipset.*`, `src/hal/**` all at zero diff. Bare-Metal Target
Validation is not applicable to a design phase.

# 4. Resumption point

If this phase is interrupted: read the Gate 0 record, then ADR-0015,
then the Gate 2 reviews in `docs/` (if present); the milestone state
file's "Next Atomic Action" names the exact next step.
