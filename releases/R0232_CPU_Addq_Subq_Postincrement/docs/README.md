# R0232 — Release-Specific Documentation

R0232 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. The write-back-only-on-success ordering
inside each handler body reuses `handle_eor_l_dn_pi`'s own R0213
shape directly (re-derived, not called as a shared function) —
instruction semantics (documented in
`specs/addq_subq_pi_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why the write-back ordering needed re-confirmation, not assumption

Address Register Indirect (R0230-R0231) has NO auto-modify at all -
there was no ordering question to answer there. Postincrement is the
FIRST ADDQ/SUBQ mechanism with a side effect on the address register
itself, so the "does the increment happen before or after the memory
operation, and does it happen at all on failure" question is
genuinely new for these two mnemonics specifically, even though the
general shape (increment only after success) was already established
by EVERY prior Postincrement-capable mnemonic in this project (MOVE,
ADD, SUB, AND, OR, EOR). Re-deriving it from EOR's own R0213 handler
directly, rather than assuming "of course it works the same way",
keeps faith with this project's own "re-verify per mnemonic" discipline
even when the answer turns out to be identical to precedent.

## Why A7's own byte-width exception isn't addressed yet

This Release covers `.L` size only, where A7 behaves identically to
every other address register (always advances by a multiple of 2
regardless of the postincrement exception's own existence). The
exception only becomes observable once BYTE-sized operands are
involved - explicitly deferred to R0233's own byte/word wave, flagged
here so it isn't silently forgotten or assumed away when that Release
begins.

See `specs/addq_subq_pi_semantics.md` for the full instruction-
semantics treatment.
