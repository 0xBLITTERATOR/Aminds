# R0492 — DTP Research Release F: the unified temporal dependency graph

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter F), after
R0491 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §10, §17 F)

Draw the conceptual dependency graph of the whole machine — producers,
consumers, state, temporal ordering, observation / invalidation /
synchronisation / publication points — integrating CPU, memory, chipset,
HAL and execution platform, and classify every edge into the brief's five
categories (immediate causal; deferrable; parallelizable deferrable;
conditionally parallelizable; non-parallelizable) with its limiting factor
(historical / architectural / HAL-execution / unresolved). Consolidate the
§9 questions across candidates and fix the worst-case slack §11's costs
will be set against in G.

## Gate 0

No new measurement: F integrates A–E. Every figure is a frozen release's,
cited by file and line: R0485 (`:181–194`, `:231–246`, `:496–522`), R0486
(`:96–172`, `:185–219`, `:229–231`, `:262–290`), R0487 (`:220–283`,
`:434–466`), R0490 (§3.1–3.11 with the flush sets `:574–680` and
`:760–770`, F-D1–F-D7 `:916–965`, `:991–1030`), R0491 (§1, §3, §4, §5);
`boot.S:24–32`; ADR-0037 D5 (`0037:467, 500–508`), ADR-0046 D2, ADR-0034
D2/A1, ADR-0059 A2/D3, ADR-0052 D2, ADR-0056 C-AD1; the execution
document Sec. 6.1, 7, 10, 13, 18.2, 21.1 as R0491 §4.3 read them. Model
in force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/temporal_dependency_graph.md`, revision 1. Citation pass (DTP-3,
DTP-6, DTP-9) before review: every line above re-read at HEAD on
2026-09-23; every sentence of the analysis that names a figure grepped
for its source release's line.

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 pending on revision 1. The
reviewer's brief carries DTP-9's rule: each repair is verified by grep in
the analysis, this document and the state file before the next attempt.

## Status

Revision 1 written 2026-09-23; blind review pending.
