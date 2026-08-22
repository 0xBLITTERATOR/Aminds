# R0300 — Release-Specific Documentation

R0300 introduces **no new ADR**. Three more `k_opcode_table` rows,
reusing the already-proven A7-aliasing accessors and the already-
proven AND-opmode non-collision reasoning.

## A proven argument applied a third time, not assumed

This codebase has now used the exact same non-collision argument
three separate times: R0292 (ADDX's own predecrement form against
ADD's own real `Dn,-(An)` opcode), R0293 (ABCD's own predecrement form
against AND's own real `Dn,-(An)` opcode), and now R0300 (all three
EXG forms against AND's own opmode-based reverse-form territory). Each
time, the argument was RE-VERIFIED against the specific opcode values
involved, not assumed to transfer automatically from the prior
instance - a bit-field argument that happens to work for one pair of
mnemonics does not automatically hold for a different pair without
checking the actual fixed bits involved. This Release's own regression
test makes the check permanent and explicit
(`test_exg_does_not_misdecode_abcd_or_and`), labeled as the
"load-bearing check" the same way the prior two instances were.

## The simplest possible instruction body in this codebase's own history

EXG has no size field, no addressing modes, no extension words, and
touches no CCR bits - its own handler bodies are three or four lines
of actual logic each. This is worth noting explicitly: not every
Release in a mature instruction set needs to wrestle with a genuinely
new mechanism or an "Undefined" flag resolution. Sometimes the correct
scope really is this small, and forcing extra ceremony onto a
three-line register swap would violate this project's own "no
premature complexity" discipline as surely as under-scoping a
genuinely complex instruction would.

See `specs/exg_semantics.md` for the full instruction-semantics
treatment, including the opcode table and the AND-opmode collision
analysis.
