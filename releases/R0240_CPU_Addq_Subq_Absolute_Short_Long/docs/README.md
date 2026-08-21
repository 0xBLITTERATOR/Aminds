# R0240 — Release-Specific Documentation

R0240 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twelve more rows. Each handler body reuses
`handle_eor_l_dn_aw`'s/`handle_eor_l_dn_al`'s own R0221/R0223
address-computation shape directly (re-derived, not called as a
shared function), combined with the already-proven R0230/R0231 CCR
idioms — instruction semantics (documented in
`specs/addq_subq_aw_al_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why this Release batches twelve handlers into one

This is the first Release executed under Francesco's CPU Architecture
Release Optimization Protocol (2026-08-21). The protocol directs
Claude to determine release scope from the actual repository state,
batching aggressively when patterns are already proven and reserving
small isolated releases for genuinely new architecture. Absolute
Short and Absolute Long qualify for batching on every count the
protocol names: both reuse CCR idioms already proven at R0230/R0231
without modification, both share the exact same three-fallible-
operation shape already proven at Displacement/Indexed, neither
introduces any new CPU state or register-aliasing surface (indeed,
neither reads a register at all for the destination address - the
simplest `<ea>` shape of all seven), and both were validated together
with zero test-authoring bugs on the first run, confirming the
batched scope was not an over-reach.

## Why the sign-extension fact is documented, not silently assumed tested

`specs/addq_subq_aw_al_semantics.md` records explicitly that this
project's own 1024-byte flat host Memory model cannot represent an
address large enough to positively distinguish Absolute Short's own
sign-extension from zero-extension via any in-bounds test. The
implementation still follows EOR's own already-proven formula exactly;
the limitation is about *host-test observability*, not implementation
correctness, and is flagged here so a future reader does not mistake
the absence of that specific test for an oversight.

See `specs/addq_subq_aw_al_semantics.md` for the full instruction-
semantics treatment.
