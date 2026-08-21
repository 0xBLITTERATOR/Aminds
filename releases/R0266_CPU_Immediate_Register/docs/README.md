# R0266 — Release-Specific Documentation

R0266 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: fifteen more rows, filling out the immediate-group opcode
nibble R0265 opened.

## Why "batch aggressively" did not mean "trust one formula for all five"

The whole point of this Release was to cash in on R0265's own
isolation of the one genuinely new question (the opcode shape). It
would have been easy to read that as license to move fast on
everything else too — write one CCR formula, apply it to all five
mnemonics, and move on. That temptation was resisted specifically
because "these five mnemonics are similar" is not the same claim as
"these five mnemonics have the same CCR shape," and the codebase
already had the answer sitting in five existing Dn,Dn handlers. Each
one was read directly before its own `*I` sibling was written. The
payoff of doing this carefully rather than quickly was catching the
real split (ADDI/SUBI mirror X into C; ANDI/ORI/EORI never touch X at
all) as a confirmed fact rather than an assumption that could have
silently been wrong for one of the five.

## Why EORI got its own dedicated test instead of just a comment

It would have been enough, strictly, to note in a comment that "EORI
is new, unlike the other four." A comment doesn't fail a build if the
claim turns out to be wrong. A test does. Given that this specific
claim — "there is no existing way to XOR an immediate into a
register" — is exactly the kind of thing a future refactor or an
overlooked opcode could quietly undo without anyone noticing (someone
adds an EOR-with-immediate-EA form to close a perceived gap, not
realizing EORI already exists and would then collide or duplicate),
it earns a standing, running check rather than a one-time note.

## Why the `0x0000` collision concern was resolved by running verify, not by reasoning about it

Grep is a text search, not a decoder. It cannot tell "opcode word
written for dispatch" apart from "zero used as a displacement" apart
from "zero used as an expected register value." Rather than manually
read through every one of the several dozen `0x0000u` hits across the
test tree to classify each one by hand, the faster and more reliable
check was to let the actual dispatcher answer the question: implement
the handlers, wire the table, and run the full suite. If any existing
test had been executing opcode `0x0000` expecting rejection, it would
have failed the moment ORI.B's own real effect started decoding
there. It didn't. That is stronger evidence than any amount of manual
grep-reading would have produced.

See `specs/immediate_register_semantics.md` for the full instruction-
semantics treatment.
