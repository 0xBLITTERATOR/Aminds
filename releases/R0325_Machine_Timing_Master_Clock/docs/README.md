# R0325 — Release-Specific Documentation

R0325 opens the Machine Timing milestone. Three documents in this folder
are milestone-wide and are cited by later Machine Timing Releases rather
than re-derived (the project's existing "cite the originating Release"
convention — e.g. `am_memory.h` citing R0003's `interim_memory_model.md`):

- `research_machine_timing_ground_truth.md` — the Research record
  (Roadmap Sec 6): every timing fact this milestone relies on, quoted
  from the Amiga Hardware Reference Manual and the M68000 User's Manual,
  including the first source-read transcription of AHRM Figure 6-9 (DMA
  slot positions) and all of the User's Manual's Section 8 instruction-
    timing tables; plus the hypotheses register H-1…H-7 for what the sources
  do *not* settle and the disclosed simplification S-1 (fetch-ahead).
- `machine_timing_architecture.md` — the milestone's architecture design:
  the CCK time model, the execution model (CPU-driven, bus-synchronised,
  lazy chipset catch-up), the timed bus path, CPU timing exposure,
  interrupt wiring plan, the HAL/real-time boundary, the Release sequence
    R0325 → R0326 → R0327, and the open decisions surfaced for Francesco
  (resolved at Gate 2, 2026-08-22).
- `gate2_architecture_review_pass2.md`, `gate2_architecture_review.md`,
  `adr0013_independent_review.md` — the three Gate 2 reviews (two
  `gate-architecture-review` passes, A and B, run in parallel; and the
  independent structured review Francesco specified, run blind to both
  and reconciled against them in its appendix). All Fable under the
  override, all PASS WITH CONDITIONS; Francesco approved the merged
  condition set on 2026-08-22.

The normative decisions are in **ADR-0013**
(`docs/adr/0013-cck-master-clock-and-machine-step.md`, Accepted
2026-08-22), the first ADR of this milestone and the one ADR-0003
required it to produce.

## Model policy for this Release

Gates 0–2 ran on Fable 5 at effort Max under the design-phase override in
`CLAUDE.md` (confirmed: `/model fable` acknowledged by the harness;
`effortLevel: max` in `~/.claude/settings.json`). The Gate 3 model is a
per-Release decision made at Gate 2 (the override's scope excludes it);
the Release Document records the recommendation (Opus, ordinary rule 13)
and the review's own decision.

## Process note

This Release was deliberately preceded by Research and by a milestone-
wide design before its own scope was fixed, because Machine Timing is
the largest architectural transition in the project so far (a real clock
interleaving with CPU execution, DMA, and bus arbitration). The Release
itself is then small — the clock alone — per Roadmap Sec 10 (Incremental
Progress, Human-Scale Increments).
