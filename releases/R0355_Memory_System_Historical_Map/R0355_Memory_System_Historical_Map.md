# Release R0355
## Memory System — The Historical Address Map

**Release ID:** R0355 · **Status:** GATE 3 (ADR-0016 D1/D2/D6, first of
the three-release split; Accepted subject to ratification)
**Milestone:** Memory System · **Manifest** 1.3 · **Roadmap** 1.3
**Gate 3 model (both reviews' recorded recommendation):** Opus via
`gate-new-mechanism-implementation`.

# 1. One concept

The historical address map: per-cycle region decode over the 24-bit
space, chip/ROM storage, 24-bit masking with wrap, conventions
H-M1/H-M3/H-M5, `am_memory_load_rom`, retirement of the interim store —
and the disclosed migration of the test tree's fault-injection
mechanism to the `-Wl,--wrap` harness (ADR-0016 D8).

# 2. Interim posture, disclosed

Until R0356 delivers the access class, every window times as
ARBITRATED through the unchanged R0352 bus engine. No overlay yet
(R0357): composed reset still fetches zeros from chip — today's
behaviour, unchanged.

# 3. Gate trail

Gate 0/1: this document + specs/. Gate 2: ADR-0016's two-pass review
(this release implements reviewed decisions). Gate 3: the subagent.
Gate 4: orchestrating session re-runs verify + spot review. Gate 5:
freeze. Target: N/A (host-side; the 16 KiB target-stack design
constraint is recorded, no target code changes).
