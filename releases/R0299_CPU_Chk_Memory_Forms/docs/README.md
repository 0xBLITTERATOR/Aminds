# R0299 — Release-Specific Documentation

R0299 introduces **no new ADR**. Ten more `k_opcode_table` rows,
reusing CMPA's own already-proven source-`<ea>` ladder combined with
R0298's own already-proven bounds-check-and-trap mechanism, now shared
via one helper function instead of duplicated across eleven handlers.

## Verifying a refactor before building on top of it

This Release's own first real step was not writing new code but
proving old code still worked: extracting `chk_check_bounds` out of
`handle_chk_w` and re-running R0298's own already-frozen test suite
UNCHANGED, before writing a single new test for the ten new forms.
This matters because a refactor bug hidden underneath eleven new
passing tests would be far harder to isolate than one caught
immediately against the ORIGINAL, already-trusted behavior. This is
the same discipline this codebase applies whenever a previously
release-specific piece of logic gets promoted to shared status - the
old behavior is the ground truth the new shared version must match
exactly, not merely "seem to work" against fresh tests that were
written with the new code already in mind.

## Why full depth for (An) alone, not every form

CHK's own remaining ten forms all delegate to the identical
`chk_check_bounds` decision logic - the only thing that differs
between them is how the SOURCE address is computed, a concern already
proven correct dozens of times over by CLR/NEG/NOT/NEGX/NBCD/TAS/CMPA
and every other memory-form family in this codebase's own history.
Re-proving the bounds-check-and-trap decision itself (in-bounds,
both trap directions, full atomicity on failure) for every single
addressing mode would be pure repetition with no new risk surface;
`(An)` gets that full treatment once, and the remaining nine forms
each get exactly the one test that actually carries new information:
does this SPECIFIC addressing mode compute the right address and
advance `pc` by the right amount.

See `specs/chk_memory_forms_semantics.md` for the full opcode table
and the `chk_check_bounds` signature.
