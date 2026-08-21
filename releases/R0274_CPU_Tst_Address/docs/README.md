# R0274 — Release-Specific Documentation

R0274 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to TST's own Dn-form base.

## Why this Release generated fresh templates instead of transforming a sibling's own source

Every memory-form Release since R0269 (ADDI, SUBI, ANDI, ORI, EORI)
derived its own 21 handlers by mechanically transforming an
immediately preceding sibling's own frozen source, each differing
from its source in exactly one dimension (an arithmetic formula
substitution, a deletion of arithmetic logic, or a single operator
swap). TST's own memory forms differ from CMPI's own R0267 source in
THREE dimensions simultaneously: no immediate fetch at all (TST has
no second operand), no write-back (a property TST shares with CMPI,
but now combined with the missing immediate), and PC advancement that
is uniform across size rather than shifted by an immediate's own
width. Transforming CMPI's own source via text substitution would
have required simultaneously deleting the immediate-fetch block,
renumbering every extension-word/address-read offset that depended on
where the immediate used to sit, AND recomputing four different final
pc-increment values whose old values (4, 6, 8, 10) do not map
one-to-one onto their new values (2, 4, 4, 6, 6, 6) — a transformation
dense enough with interacting changes that a blind substitution script
risked silently compounding errors across all three dimensions at
once. Instead, this Release generated its own 21 handlers from
explicit per-form Python templates, each parameterized only by size
and fully spelled out otherwise, keeping every structural difference
visible in the generator's own source rather than folded into
substitution-pattern assumptions.

## Why a representative sample was still read before wiring, despite the different generation method

R0267's own Release Document established the lesson after catching a
real generator-script bug; every memory-form Release since has
applied it proactively regardless of whether the generation method
was mechanical transformation or (as here) template-based generation.
Three of the twenty-one generated handlers (DI, IX, AL — chosen to
cover the ea-extension-word, indexed, and absolute-address address-
computation cases respectively) were read in full before the table
was wired, confirming the pc offsets and addressing computation
matched the derivation in `specs/tst_address_semantics.md` exactly.

## Why the pre-existing R0260 regression test needed re-verification, not just a grep pass

`test_tst_b_does_not_misdecode_w_l_shapes_or_memory_destination_form`
already asserted a memory-destination TST opcode was rejected, before
this Release existed. A shallow read might assume this test's own
assertion would flip now that memory forms are implemented. Direct
bit-level inspection showed the test's own opcode uses mode field
`001` (Address Register Direct) while this Release's own new AI form
uses mode `010` (Address Register Indirect) — genuinely different,
still-illegal-vs-now-legal encodings that never collide. The test
requires no modification and was re-run unchanged to confirm this
conclusion empirically, not just derived on paper.

See `specs/tst_address_semantics.md` for the full instruction-
semantics treatment.
