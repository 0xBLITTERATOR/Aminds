# R0233 — Release-Specific Documentation

R0233 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Combines R0232's own postincrement
write-back-only-on-success shape with R0231's own AI byte/word
partial-width CCR idiom - a data-flow/instruction-semantics matter
(documented in `specs/addq_subq_pi_semantics_bw.md`), not a
dispatch-mechanism or module-boundary change.

## This closes Postincrement entirely for both mnemonics

With R0233's own freeze, Postincrement is the SECOND of ADDQ's/SUBQ's
own seven expected `<ea>` mechanisms to reach 100% completion at all
three sizes — mirroring EOR's own R0213-R0214 closure of this
identical mechanism exactly. Four mechanisms remain: Predecrement,
Displacement, Indexed, Absolute Short, Absolute Long. (Address
Register Indirect closed at R0230-R0231; Postincrement closes here.)

## Why A7's own byte-width exception needed re-derivation, not assumption

`postincrement_byte_amount` has existed since R0031 and has been
reused, unchanged, by every Postincrement-capable mnemonic since
(MOVE, ADD, SUB, AND, OR, EOR). It would be easy to assume "of course
it applies to ADDQ/SUBQ too" without checking - but this project's own
discipline is to re-derive per mnemonic, even when the answer is
expected to be identical to precedent. Direct inspection of
`handle_eor_b_dn_pi`'s own R0214 usage confirmed the helper's own
applicability is unconditional (it depends only on which register is
being postincremented, not on which mnemonic is doing the
postincrementing) - but the confirmation itself, and the dedicated
tests proving both the A3-by-1 and A7-by-2 cases explicitly, are the
actual deliverable here, not just the code reuse.

See `specs/addq_subq_pi_semantics_bw.md` for the full instruction-
semantics treatment.
