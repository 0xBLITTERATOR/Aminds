# R0084 — Release-Specific Documentation

R0084 introduces **no new ADR** — the 83rd consecutive Release
reaching this determination (after R0006 through R0083), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` (extension word) then
   `am_memory_read8`/`read16` (narrow effective-address read), all
   already-existing primitives composed the same way R0072 already
   established for Indexed's own byte/word wave.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced. The two handlers narrow the operand width
of the already-proven `.L` PC-Relative Indexed shape (R0083) while
keeping the base and index formulas unchanged.

## Only TWO new rows, not four — the same structural consequence
already established at R0082

R0084 adds only TWO rows (not the usual four), because R0083 already
established, via real hardware constraint, that PC-Relative Indexed
has no write direction at any size — the same structural pattern
R0082 already documented for PC-Relative Displacement's own byte/word
wave. This confirms the pattern generalizes to a SECOND no-write-
direction mechanism, not a coincidence specific to Displacement.

## MILESTONE THIS RELEASE ESTABLISHES

R0084 closes ADD's own PC-Relative Indexed mechanism completely — all
three sizes, its own ONLY direction — the NINTH ADD addressing-mode
mechanism to reach full completion. Only Immediate addressing remains
as ADD's own tenth and final mechanism.

See `specs/add_pcix_dn_semantics_bw.md` for the full instruction-
semantics treatment.
