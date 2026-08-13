# R0056 — Release-Specific Documentation

R0056 introduces **no new ADR** — the 51st consecutive Release
reaching this determination (after R0006 through R0055), reasoned
fresh against Manifest §7.5's actual bar.

## Why the byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing
   since R0027.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

R0055 already proved the combined extension-word-decode/pc-relative-
base computation at `.L` size; this Release only narrows the FETCHED
VALUE's own width, reusing R0009's own already-proven two-sided
partial-width write idiom. This is a data-flow-level width change, not
a new subsystem relationship or dispatch shape.

## Re-confirmed, not assumed: no new machinery at these sizes

It would have been easy to assume "byte/word wave introduces nothing
new" transfers automatically from R0054's own analogous conclusion —
but R0054's own finding was reached for PC-relative Displacement,
which has no index register at all. This Release checked the actual
facts for PC-relative INDEXED specifically: the brief-extension-word
decode and the mixed A7-aliasing case (base not applicable, index can
be A7) are both entirely size-independent by construction (neither the
extension word's own bit layout nor the index value's own
sign-extension-per-W/L-bit logic depends on the fetched value's own
width) — confirmed by inspection, not assumed.

## The second structurally read-only mechanism now fully complete

With this Release, PC-relative Indexed addressing closes its own
entire coverage — all three MOVE sizes, permanently read-only,
mirroring R0053-R0054's own PC-relative Displacement completion
pattern exactly. MOVE's own addressing-mode surface is now down to
its FINAL sub-form: immediate addressing (mode 111/100).

See `specs/move_pcix_dn_semantics_bw.md` for the full instruction-
semantics treatment.
