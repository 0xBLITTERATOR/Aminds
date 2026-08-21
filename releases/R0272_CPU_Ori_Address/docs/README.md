# R0272 — Release-Specific Documentation

R0272 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to ORI's own Dn-form base.

## Why this Release is the smallest transformation yet, and why that didn't relax the verification discipline

ANDI's own R0271 removed carry/overflow logic entirely when deriving
its own handlers from ADDI's own R0269 source, since a bitwise
operation has none. This Release's own transformation is even
smaller: ORI's own CCR shape is IDENTICAL to ANDI's own (both are
N/Z-from-result, V/C-unconditionally-cleared, X-untouched), so the
ONLY substitution needed when deriving these 21 handlers from ANDI's
own R0271 source was the operator itself, `&` becoming `|`. It would
be tempting to treat a single-character-class substitution as too
small to need the same verification rigor larger transformations
received. It received it anyway: the transformation script asserted
the complete absence of leftover `handle_andi_` naming and `a & b`
expressions across its own output before any line reached
`am_cpu.c`. A one-character operator substitution applied to the
wrong occurrence, or missed in one of twenty-one near-identical
handlers, is exactly the kind of error that "looks too simple to get
wrong" until it is wrong.

## Why the two grep hits in unrelated files were investigated rather than dismissed

`test_cpu_ext.c` and `test_cpu_swap.c` both contain the literal string
`0x0078` in comments describing their own unrelated data values. A
grep for this Release's own new MATCH values (which include
`0x0078`... no — actually `AM_CPU_OPCODE_ORI_W_AW_MATCH` is `0x0078`)
surfaced these as textual hits. Rather than dismissing them as
"obviously just comments," the same resolution this project used for
R0266's own `0x0000` ambiguity was applied: the full `verify` target
was run and confirmed zero regressions, which is the only evidence
that actually distinguishes a coincidental textual match from a real
opcode collision — grep alone cannot make that distinction when a
hex literal can legitimately appear as either an opcode or a data
value.

## Why ORI was kept solo rather than batched with EORI

EORI's own Dn-only forms already exist and share this Release's own
addressing surface and identical CCR shape, modulo the bitwise
operator (`^` instead of `|`). Batching it onto this Release would
have produced a 42-handler effort, repeating the exact
over-large-Release risk R0269's own docs/README.md first reasoned
through. ORI's own 21 handlers already match the established ceiling.
EORI's own memory forms come next, on their own — closing the entire
five-mnemonic immediate memory-form effort ADDI/SUBI/ANDI/ORI/EORI
first opened at R0269.

See `specs/ori_address_semantics.md` for the full instruction-
semantics treatment.
