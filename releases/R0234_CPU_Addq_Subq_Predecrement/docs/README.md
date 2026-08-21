# R0234 — Release-Specific Documentation

R0234 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. The decrement-before-access ordering inside
each handler body reuses `handle_eor_l_dn_pd`'s own R0215 shape
directly (re-derived, not called as a shared function) — instruction
semantics (documented in `specs/addq_subq_pd_semantics.md`), not a
dispatch-mechanism or module-boundary change.

## Why Predecrement was re-derived, not assumed from Postincrement by symmetry

It would have been tempting to write the handler by simply "inverting"
Postincrement's own logic (decrement instead of increment, apply
before instead of after) without checking a real reference
implementation. This project's own discipline instead required
checking `handle_eor_l_dn_pd`'s own actual R0215 source directly - and
while the answer turned out to confirm the expected mirror-image
shape, the confirmation itself (not the assumption) is what Gate 0
delivers. The subtlety that would have been easy to get wrong: whether
the "new address" is computed and used as a plain local value (correct)
versus tentatively written into An and then rolled back on failure
(a plausible-sounding but wrong alternative implementation this
project's own EOR handler rules out by never touching `write_address_
register` until after the write succeeds).

## Why the address-collision test bug is worth documenting explicitly

This project has now shipped over 30 `<ea>`-mode Releases without a
single opcode/data address collision in any test - until Predecrement,
whose own operand address (`An - 4`) is structurally different from
every prior mechanism's own address (which either equals `An` directly,
or is computed via a genuinely separate displacement/index calculation
far from any natural "nearby" choice). The bug is not evidence of
carelessness so much as evidence that Predecrement genuinely
introduces a new opportunity for this specific mistake - worth naming
explicitly so a future Release extending Predecrement's own byte/word
wave (R0235) doesn't reintroduce it.

See `specs/addq_subq_pd_semantics.md` for the full instruction-
semantics treatment.
