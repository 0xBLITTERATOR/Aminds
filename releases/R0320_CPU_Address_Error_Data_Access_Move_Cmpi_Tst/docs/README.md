# R0320 — Release-Specific Documentation

R0320 introduces **no new ADR** - reuses ADR-0011 unchanged.

## Closing MOVE's own family properly, not just numerically

MOVE was the first mnemonic to receive the wrapper treatment (R0311),
but only on its own simplest addressing mode - deliberately, per
ADR-0011's own conservative-slice reasoning. R0320 closes MOVE's own
remaining coverage, and does so by verifying rather than assuming the
auto-modify-on-trap behavior: the specific claim ("A0 is not
incremented when the access traps") was checked against the actual
handler source before it became a test assertion, not inferred from
the general pattern other handlers follow. This distinction matters
because MOVE's own Postincrement/Predecrement forms are the FIRST
converted handlers in the entire campaign with a register side effect
beyond the Memory access itself and the eventual CCR update - a
genuinely different shape from every prior slice, even though the
Memory-access wrapping itself required no new logic.

## Prefix collision avoided by construction, then verified

`handle_move_` alone would have swept in MOVEA, MOVEM, and MOVE USP/
CCR/SR - three families deliberately scoped to separate Releases (one
already done, two still pending). Using the precise `handle_move_b_`/
`handle_move_w_`/`handle_move_l_` prefixes avoided the collision by
construction; a post-hoc diff-based check confirmed no accidental
inclusion before the change was trusted.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11.

See `specs/data_access_alignment_semantics.md` for the full auto-
modify-on-trap argument.
