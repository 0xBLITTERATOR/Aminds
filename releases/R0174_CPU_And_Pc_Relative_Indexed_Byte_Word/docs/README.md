# Docs — R0174

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this Release
  adds exactly two rows, decoded the same linear-scan way every prior
  row has been.
- ADR-0005 (CPU-Memory interaction) is unaffected — this Release calls
  `am_memory_read16` (extension word) then `am_memory_read8`/`read16`
  (narrow effective-address read), all already-existing primitives
  composed the same way R0162 already established for Indexed's own
  byte/word wave.
- No new helper is introduced. The two handlers narrow the operand
  width of the already-proven `.L` PC-Relative Indexed shape (R0173)
  while keeping the base and index formulas unchanged.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0019's own byte/word finding.

## Only TWO new rows, not four — the same structural consequence
already established at R0172-R0173's own precedent

R0174 adds only TWO rows (not the usual four), because R0173 already
established, via real hardware constraint, that PC-Relative Indexed
has no write direction at any size — the same structural pattern
R0172 already implied for PC-relative Displacement's own (nonexistent)
byte/word write wave. This confirms the pattern generalizes to a
SECOND no-write-direction mechanism within AND's own history, not a
coincidence specific to Displacement.

## MILESTONE THIS RELEASE ESTABLISHES

R0174 closes AND's own PC-Relative Indexed mechanism completely — all
three sizes, its own ONLY direction — the NINTH AND addressing-mode
mechanism to reach full completion. Only Immediate addressing remains
as AND's own tenth and final mechanism. This is the thirty-first
consecutive Release in AND's own fresh sub-streak (51st overall since
R0123's own ADR-0008) to reach this conclusion.

See `specs/and_pcix_dn_semantics_bw.md` for the full instruction-
semantics treatment.
