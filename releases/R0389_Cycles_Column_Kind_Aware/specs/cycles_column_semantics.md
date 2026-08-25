# Specification — Comparing a Published Timing Figure

## S-1 — Compare by KIND; equality is only ever right for EXACT

| kind | the promise | the correct test |
|---|---|---|
| `EXACT` | this is the figure | `ours == corpus` |
| `MAXIMUM` | an upper bound | `corpus <= ours` |
| `CONVENTION` | describes the entry, not the instruction | not comparable |
| `UNAVAILABLE` / `NONE` | no figure | never agreement |

Testing a MAXIMUM for equality reports a **disclosed** figure as a
defect and hides the outcome that is a real one.

## S-2 — `corpus > published maximum` is a failure and must be loud

It does not disagree with the maximum; it **falsifies** it, meaning
either the transcription or the source reading is wrong. It gets its
own counter, printed unconditionally, marked in the output.

Corpus-wide at R0389: **zero**.

## S-3 — Normative: every AM_OK exit of a publishing handler publishes

If a row's `publishes_timing` gate is 1, the dispatcher writes nothing
behind a successful return. So a handler exit that returns `AM_OK`
without publishing leaves the **previous instruction's** figures
standing — the stale-value failure ADR-0014 Decision 3 forbids.

**A handler with more than one `AM_OK` exit must publish on every one
of them.** `divs_w_finish` had three and published on two.

The test for such a path must run a *different* instruction first and
assert its figures were displaced; asserting the expected cell alone
also passes against a handler that published nothing, whenever the
field happens to start empty.

## S-4 — A count that cannot be compared is still reported

Never folded into agreement, never folded into divergence. Each kind
gets its own line, including when it is zero (the same rule R0387 S-5
established for dropped cases).
