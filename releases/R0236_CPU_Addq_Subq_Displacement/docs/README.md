# R0236 — Release-Specific Documentation

R0236 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. The extension-word-read-then-effective-
address-compute ordering inside each handler body reuses
`handle_eor_l_dn_di`'s own R0217 shape directly (re-derived, not
called as a shared function) — instruction semantics (documented in
`specs/addq_subq_di_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why Displacement was re-derived, not assumed from any prior mechanism

Every ADDQ/SUBQ `<ea>` mechanism through R0235 (Address Register
Indirect, Postincrement, Predecrement) reads/writes exactly two
Memory operations and never touches an extension word. It would have
been a mistake to assume Displacement follows the same two-operation,
extension-word-free shape merely because it is "just another `<ea>`
mode" in the same family — instead, `handle_eor_l_dn_di`'s own actual
R0217 source was checked directly, confirming the extension word is
read FIRST (a new, distinct fallible operation), the displacement is
sign-extended, the effective address is computed via an `int64_t`
intermediate to avoid signed-overflow UB, and `pc` advances by 4 (not
2) to account for the extension word. None of these facts could have
been safely assumed from ADDQ's/SUBQ's own prior mechanisms alone.

## Why the address-collision lesson was pre-applied here too

R0234's own reactively-discovered bug (an operand address that is not
simply `An` itself risks colliding with the opcode-fetch address) was
already applied proactively once, at R0235's own Predecrement
byte/word wave. Displacement introduces its own distinct
non-`An`-equal effective address (`An + displacement`), so the same
proactive discipline was applied again here from the start — every
test address was pre-planned into separated ranges before any test
was written, resulting in zero test-authoring bugs, continuing the
pattern established at R0235.

See `specs/addq_subq_di_semantics.md` for the full instruction-
semantics treatment.
