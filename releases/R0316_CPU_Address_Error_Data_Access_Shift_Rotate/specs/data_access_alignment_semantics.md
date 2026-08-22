# R0316 — Data-Access Alignment Semantics

## Reused, unchanged mechanism

R0316 introduces no new primitives. It applies R0311's own wrapper
functions (word size only - `data_read16`/`data_write16`) and the
uniform conversion pattern to 112 more call sites, across the eight
shift/rotate mnemonics' own entire Memory `<ea>` form.

## Word-only, single-bit: no new addressing variety, one fewer size

Real MC68000 hardware restricts memory-operand shift/rotate to word
size, single-bit only - the register-count mechanism (`Dn` count or a
literal 1-8 count) that governs Dn-destination shift/rotate does not
exist for the memory form; a memory-operand `ASL.W (An)` always shifts
by exactly one bit. This means the family contributes zero `.L`
call sites and zero register-count-field decoding to the wrapper
conversion - each of the 56 converted handlers has exactly the same
`reg_an`-only opcode field structure as CLR's/NOT's/NEG's/NEGX's own
word forms (R0315), read via `read_address_register`, with no
register-count or size-selection logic to account for.

## Read-modify-write shape, unchanged from R0315

Each handler reads the destination word via `data_read16`, computes
the shifted/rotated result and its own CCR effects (which the wrapper
conversion never touches), then writes the result back via
`data_write16` at the same address - identical in structure to CLR's/
NOT's/NEG's/NEGX's own shape, differing only in the arithmetic between
the read and the write.

## Script fix confirmed precautionary here

A check of all eight mnemonics' own memory-form handlers confirmed
none use a multi-line trailing comment on the read-failure path (all
use the single-line "cpu completely untouched: the destination read
failed" convention). R0315's own comment-matching fix was therefore
not load-bearing for this specific conversion, but using the corrected
script (rather than reverting to the pre-R0315 version) remains the
correct default for every future batch in the campaign.
