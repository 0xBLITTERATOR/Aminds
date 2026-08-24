# R0369 — Documentation

## No new ADR

Reasoned fresh. This release adds a test instrument. It introduces no
mechanism into the machine, changes no boundary, creates no CPU state,
and leaves `src/` and `include/` with empty diffs.

The `--wrap` lever is not new (R0355 established it, R0367 reused it);
the one constraint that follows from a third user of it is recorded in
`specs/mcl68_instrument.md` S-4.

What this release does create is a normative operating rule — the
monotone frontier, S-2 — which is where a future change to the ratchet
must be argued.
