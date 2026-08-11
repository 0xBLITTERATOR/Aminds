# R0036 — Release-Specific Documentation

R0036 introduces **no new ADR** — the 31st consecutive Release
reaching this determination (after R0006 through R0035), reasoned
fresh against Manifest §7.5's actual bar.

## Why closing the full matrix still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_write8`/`write16`, both already-existing
   primitives, exactly as R0028 and R0032 already do.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

Neither boundary moves. Completing a matrix is a milestone in scope
coverage, not a new subsystem relationship.

## The "reuse across directions, not across mechanisms" distinction,
now exercised on both sides

R0033 drew a line: don't reuse a byte-size-exception helper across two
DIFFERENT auto-modifying mechanisms (postincrement vs. predecrement),
even when the computed values coincide, because the call site would
misleadingly suggest the wrong mechanism. R0031→R0032 already showed
the OTHER side of that same line for postincrement: reusing
`postincrement_byte_amount` across postincrement's own read and write
handlers is correct, because both call sites govern the SAME
mechanism. R0036 shows the identical pattern holds for predecrement:
`predecrement_byte_amount` (R0035) is reused UNCHANGED in this
Release's own `handle_move_b_dn_pd`, with no new helper introduced.
The distinguishing test is always "same mechanism, different
direction" (reuse) versus "same direction, different mechanism" (don't
reuse) — never simply "the numbers match."

## Matrix-completing, confirmed as "no new mechanism" once more

R0030, R0032, and R0034 each confirmed that a Release completing an
addressing mode's own read/write matrix at a given width typically
needs no new mechanism — R0036 makes the same finding a fourth time,
this time completing not just one mode's own matrix but the FULL
three-mechanism, three-width grid built by this project so far (see
`specs/move_dn_pd_semantics_bw.md`'s own table).

See `specs/move_dn_pd_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding derivation and the
completed matrix table.
