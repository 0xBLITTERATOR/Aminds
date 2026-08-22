# R0322 — Release-Specific Documentation

R0322 introduces **no new ADR** - reuses ADR-0011 unchanged, applying
it to a genuinely different call shape (a trap inside a shared helper
propagating to its own caller) that R0321 identified but deliberately
did not attempt to solve mid-Release.

## Twelve Releases, one campaign, closed deliberately

ADR-0010 (R0310) first flagged the data-access rollout as
"materially larger" than a single Release could responsibly absorb.
ADR-0011 (R0311) then designed the wrapper mechanism and proved it on
one small slice. Ten more Releases (R0312-R0321) extended that same
mechanism across every mnemonic family in the codebase, each one
either confirming the mechanism generalizes to a new addressing or
access shape (Displacement, PC-relative, two-extension-word,
discarded-read, reversed-role, opcode-embedded-operand, zero-write,
different-downstream-exception, auto-modify-not-committed-on-trap,
pre-existing-privilege-gate-ordering, two-sided-Memory-access) or
finding and fixing a real bug along the way (R0315's multi-line-
comment regex; two separate R0284-class shell-quoting bugs, at R0310
originally and now again here). R0322 closes the campaign by solving
the one genuinely different propagation shape (MOVEM's own shared
helpers) that no prior slice's own mechanical script could safely
handle. This is the Release Optimization Protocol's own batching
discipline working exactly as designed across an unusually long
arc: aggressive reuse where a pattern holds, a real design step
where it doesn't, and an explicit stopping point once the disclosed
scope is actually exhausted - not stopping early, and not continuing
past the point where "just running the script again" stops being
honest about what's happening.

## What remains, stated precisely

The 871-call-site scope this campaign set out to close (R0312's own
Gate 0 inventory) is now 100% converted. What remains, EXPLICITLY
NOT part of that scope and NOT closed by this Release:

- **21 ambiguous SP-relative implicit push/pop sites** (PEA/JSR/BSR/
  RTS/RTR/RTE/LINK) - flagged at R0312's own Gate 0 as needing their
  own scope decision, since real A7 has no alignment enforcement
  either (making them architecturally in-scope) but the trap
  machinery's own SP-relative pushes raise a reentrancy question a
  future Release's own Gate 0 needs to resolve deliberately, not by
  extension of this campaign's own momentum.
- Everything ADR-0009's own Future Implications section already named
  as outside Address Error's own scope entirely: Interrupts/
  autovectoring, and the Manifest's own CPU-as-hardware-component/
  timing/bus integration work, both blocked on the Machine Timing
  milestone.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11 - the
`out_trapped` propagation design is a mechanical extension of an
already-established mechanism's own signal shape, not new
architecture or CPU state under rule 13.

See `specs/data_access_alignment_semantics.md` for the full
propagation design and its own correctness argument.
