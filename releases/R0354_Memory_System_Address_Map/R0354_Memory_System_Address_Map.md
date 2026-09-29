# Release R0354

> *(R0502, 2026-09-29 — the Frozen Reference disposition sweep, Roadmap v2.0 §9B step (1): the status line below is stale. This design release's product, ADR-0016, was RATIFIED by Francesco in writing on 2026-08-24 and implemented by R0355–R0358; the Memory System milestone closed that day. **Disposition: FROZEN (closed) as a design release — product ratified and implemented.** No other line of this document is edited.)*
## Memory System — Address Map (milestone-opening: research + ADR-0016)

**Release ID:** R0354
**Status:** DESIGN — research complete; ADR-0016 Proposed; Gate 2
two-pass review in progress; implementation (R0355) does not begin
before the union is applied and the progression is under Francesco's
standing instruction.
**Milestone:** Memory System (opened 2026-08-24 at Francesco's
instruction) · **Manifest** 1.3 · **Roadmap** 1.3
**Configured model (§7.2):** session `claude-fable-5[1m]` (Francesco's
CLI choice); no milestone pin; Gate 2 subagent at its Opus default.

# 1. Deliverables

- `docs/research_memory_system_ground_truth.md` — F-M1…F-M6 (the A500
  window table, the reset overlay with its ROM-header layout and
  RESET-instruction re-assert, OVL = CIAA PRA bit 0 at $BFE001, region
  timing classes, the 24-bit bus, the chip-register window), H-4 due
  plus H-M1…H-M6, and the configuration decision reserved to Francesco
  (512K chip / no slow / 256K ROM, provisional).
- `docs/memory_system_architecture.md` — the reasoning surface,
  including the overlay-scope argument and the blast-radius statement.
- `docs/adr/0016-historical-address-map.md` — Proposed, 9 decisions.
- Gate 2: two independent passes (second blind), verbatim in this
  folder, merged union to be applied.

# 2. Not in this release

No code. R0355 implements. Bare-Metal Target Validation not applicable.
