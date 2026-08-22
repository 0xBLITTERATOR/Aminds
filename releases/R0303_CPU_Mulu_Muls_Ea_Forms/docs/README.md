# R0303 — Release-Specific Documentation

R0303 introduces **no new ADR**. Twenty more `k_opcode_table` rows,
reusing the already-proven dispatch mechanism (ADR-0007) and R0302's
own already-proven width-widening multiply mechanism unchanged - only
the source operand's own addressing-mode computation is new, and that
computation itself reuses `read_address_register`/
`write_address_register` and the extension-word-decode idioms every
prior addressing-mode extension in this codebase already established.

## The "one mechanism, many source forms" pattern, applied a second time

`chk_check_bounds` (R0299) factored CHK's own bounds-compare/trap
logic out of `handle_chk_w` so all eleven of CHK's own source forms
could share one implementation of the genuinely new part of that
instruction. This Release applies the identical pattern to MULU's/
MULS's own genuinely new part - the width-widening multiply itself -
via two new file-local helpers, `mulu_w_finish`/`muls_w_finish`. The
refactor of `handle_mulu_w`/`handle_muls_w` to call these helpers was
verified behavior-preserving BEFORE any new coverage was written, the
same discipline R0299 established and this Release repeats rather
than assumes still holds.

## No new collision-hazard analysis needed

Unlike EOR's own R0287 discovery (a densely-populated top-nibble
family requiring an exhaustive grep before the first `verify`
attempt), this Release's own twenty new opcode values sit inside
territory (`AND`'s top nibble, opmode `011`/`111`) already established
as MULU's/MULS's own exclusive, permanently unclaimed space since
R0016 - re-confirmed, not re-derived, against EXG's own three real
rows before implementation. A proactive grep across the entire test
tree found zero collisions, and none were expected.

See `specs/mulu_muls_ea_forms_semantics.md` for the full addressing-
mode derivation and per-submode `pc` advancement table.
