# R0082 — Release-Specific Documentation

R0082 introduces **no new ADR** — the 81st consecutive Release
reaching this determination (after R0006 through R0081), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16` (extension word) then
   `am_memory_read8`/`read16` (narrow effective-address read), all
   already-existing primitives composed the same way R0061 already
   established for plain indirect's own byte/word wave.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

No new helper is introduced. The two handlers narrow the operand width
of the already-proven `.L` PC-Relative Displacement shape (R0081)
while keeping the base formula (`pc+2`) unchanged.

## Only TWO new rows, not four — a structural consequence of R0081's
own finding

Every prior byte/word wave (R0061/R0062, R0065, R0068, R0071, R0074,
R0077, R0080) added FOUR rows: two read, two write. R0082 adds only
TWO, because R0081 already established, via real hardware constraint,
that PC-Relative Displacement has no write direction at any size. This
is not an omission — it is the direct, expected consequence of a fact
already confirmed and documented at the `.L`-establishing Release.

## MILESTONE THIS RELEASE ESTABLISHES

R0082 closes ADD's own PC-Relative Displacement mechanism completely —
all three sizes, its own ONLY direction — the EIGHTH ADD
addressing-mode mechanism to reach full completion.

See `specs/add_pcdi_dn_semantics_bw.md` for the full instruction-
semantics treatment.
