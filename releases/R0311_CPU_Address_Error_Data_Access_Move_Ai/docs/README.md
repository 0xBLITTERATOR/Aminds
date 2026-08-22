# R0311 — Release-Specific Documentation

R0311 introduces **a new ADR** — ADR-0011, the second consecutive new
ADR after ADR-0010 (R0310). See `docs/adr/0011-data-access-alignment-
wrapper-layer.md` for the full context, alternatives considered, and
consequences.

## Choosing the slice: coverage over convenience

Rather than convert the first four handlers found alphabetically or
by table order, this Release deliberately chose MOVE's own plain
Address Register Indirect forms specifically because they cover BOTH
directions (read and write) and BOTH checkable sizes (word and long)
in one small family — maximizing what the slice proves about the
mechanism's own generality while minimizing the number of call sites
touched. A slice that only proved the read direction, or only word
size, would have left an open question about whether the wrapper
pattern actually generalizes; this slice closes that question in one
Release.

## A rollout campaign is a plan, not a promise deferred indefinitely

ADR-0011's own Consequences section names the remaining ~1160
unconverted call sites explicitly, and `CPU_MILESTONE_STATE.md`
tracks the campaign as a live, in-progress item — not a vague
"future work" note. The conversion pattern proven here (three lines,
mechanical, per call site) means future Releases can batch
aggressively per the Optimization Protocol's own guidance, likely
grouped by mnemonic family, now that the underlying mechanism itself
carries zero further architectural risk.

## Zero regressions: a data point, not just a convenience

R0310's own two regressions came from pre-existing tests that
happened to rely on tolerance the new enforcement removed. R0311
finding zero suggests the existing `test_cpu_move.c` suite already
consistently exercised these four handlers at even addresses only —
worth noting as mild positive evidence about the existing suite's own
address hygiene, though not something this Release set out to prove.

See `specs/data_access_alignment_semantics.md` for the full wrapper
mechanism and conversion pattern.
