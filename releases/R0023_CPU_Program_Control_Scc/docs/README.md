# R0023 — Release-Specific Documentation

R0023 introduces **no new ADR** — the 18th consecutive Release
reaching this determination (after R0006 through R0022), reasoned
fresh against Manifest §7.5's actual bar.

The dispatch mechanism (ADR-0007) is untouched: sixteen more rows,
each a fully-pinned condition value exactly like Bcc's own fourteen
rows (R0021). Each of the sixteen handlers still supplies only its own
fixed condition test; which handler runs is still decided purely by
the table's own mask/match, never by a handler reading the opcode's
own condition field at runtime.

## The mask bug is not an ADR question, but it IS worth naming why

A wrong `MASK` value does not change any architectural boundary - it
is a bug in one Release's own encoding-derivation arithmetic, fully
contained within `am_cpu.h`'s own constants. It does not touch
ADR-0005, ADR-0006, or ADR-0007's own decisions. But it is worth
stating explicitly why this Release's own docs give it as much
attention as an architectural question would normally receive: this
project's own priority order (Manifest, and the CPU Architecture
milestone's own explicit "correctness always has priority over
execution speed") treats a silent dispatch-routing bug as a more
serious defect category than almost anything else this session has
encountered - worse than a rejected-opcode edge case, because it would
have produced a plausible, non-crashing, WRONG result that could
persist undetected for a long time in any emulated program exercising
the affected conditions.

## Why exhaustive testing, not just spot-checks, was the right call

R0021's own truth-table discipline (all 16 N/Z/V/C combinations per
condition, independently re-derived formulas) was adopted for Bcc
specifically because "correctness always has priority over execution
speed" as a stated milestone-level priority, not because a specific
risk was anticipated at the time. This Release is the concrete payoff
of that earlier discipline: a bug that individual-condition spot-
checks would very plausibly have missed (since each condition's own
FORMULA was correct; only the DISPATCH ROUTING between conditions was
wrong) was caught immediately and unambiguously by the exhaustive
suite's own failure pattern. This is recorded as a lesson for every
future condition-code-consuming Release (starting with R0024's own
DBcc): the exhaustive-truth-table cost is worth paying again, not
assumed unnecessary because "the mechanism is basically the same as
last time."

See `specs/scc_semantics.md` for the full technical account of the
encoding, the two wrong `MASK` attempts, and the correct derivation.
