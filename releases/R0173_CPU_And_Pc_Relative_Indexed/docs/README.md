# Docs — R0173

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this Release
  adds exactly one row.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`read32` primitives, reused unchanged from ADD's
  own R0083 finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0144's own finding.
- The base formula (`pc+2`) and the "no write direction" finding are
  reused unchanged from R0172's own finding (itself reused from MOVE's
  own R0055/ADD's own R0083) — properties of PC-relative addressing in
  general, not specific to Displacement vs. Indexed.
- The index-decode machinery is reused unchanged from R0160's own
  Indexed finding — confirmed at MOVE's own R0055/ADD's own R0083 to be
  decoded identically regardless of what the base itself is. Combining
  R0160's own index-decode machinery with R0172's own
  program-counter-as-base machinery is a data-flow-level composition
  of two ALREADY-PROVEN mechanisms, not a new subsystem relationship or
  dispatch shape.
- The "A7 not applicable to the base, applicable to the index" finding
  is re-confirmed unchanged from R0160's own dedicated A7-as-index
  tests.

No genuinely new architectural pattern is introduced. This Release
opens AND's own ninth addressing-mode mechanism, PC-relative Indexed,
established permanently as a read-only mechanism, the SECOND AND
mechanism to have no write direction (after PC-relative Displacement,
R0172). This is the thirtieth consecutive Release in AND's own fresh
sub-streak (50th overall since R0123's own ADR-0008) to reach this
conclusion.
