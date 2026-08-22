# R0301 — Release-Specific Documentation

R0301 introduces **no new ADR**. Two more `k_opcode_table` rows,
reusing R0281's own already-proven privilege-check helper verbatim.

## Disclosing a scope boundary, not hiding it

Both RESET and STOP have real hardware effects this codebase cannot
yet represent - RESET's own external-bus pulse, STOP's own "halt
fetching" state. Rather than silently implementing only the in-scope
portion and letting a future reader discover the gap by surprise, this
Release states the boundary explicitly in three places: the header's
own doc comment, `specs/reset_stop_semantics.md`'s own scope-boundary
table, and `specs/accuracy_classification.md`. This mirrors the same
"Historical Accuracy Over Convenience" priority this project has
applied consistently - the correct response to an out-of-scope real
behavior is not to fake it, but to say clearly what is and is not
represented.

## The end of the 0x4E70-0x4E77 canary era

This Release closes the LAST two members of a reserved opcode range
this codebase's own "legally-defined-but-undecoded" test canary has
lived in continuously since R0022 first needed one (originally RTS
itself, before RTS was made real). Every canary correction from R0280
through R0297 moved the canary to a DIFFERENT member of this SAME
eight-value range, because that range's own fixed, zero-operand-field
opcodes made an unusually stable, low-maintenance choice. With RESET
and STOP now real, that entire range is spent - the canary's seventh
correction moves it to `DIVU.W Dy,Dx`, a real multi-field opcode for
the first time, meaning the next correction (whenever DIVU's own
Release arrives) will be less "automatic" than the last several were,
and worth planning for explicitly rather than assuming another flat
opcode will be waiting.

See `specs/reset_stop_semantics.md` for the full instruction-semantics
treatment, including the scope-boundary table.
